#include "catch2_compat.hpp"

#include <cmath>
#include <vector>

#include "tsqc/compression/HotLearnedCompressor.hpp"

namespace {

bool close_to(double lhs, double rhs, double tolerance = 1e-6) {
    return std::abs(lhs - rhs) <= tolerance;
}

std::vector<tsqc::core::TimePoint> points_from_values(const std::vector<double>& values) {
    std::vector<tsqc::core::TimePoint> points;
    for (std::size_t i = 0; i < values.size(); ++i) {
        points.push_back({static_cast<double>(i), values[i]});
    }
    return points;
}

} // namespace

TEST_CASE("hot learned fits quadratic family") {
    tsqc::compression::HotLearnedCompressor compressor(1e-8);
    compressor.reset("demo", "quadratic");
    for (int i = 0; i < 8; ++i) {
        const double t = static_cast<double>(i);
        compressor.append({t, 0.5 * t * t + 2.0 * t + 1.0});
    }

    const auto segments = compressor.finish_learned();
    REQUIRE(segments.size() == 1);
    REQUIRE(segments.front().kind == tsqc::compression::LearnedFunctionKind::Quadratic);
    REQUIRE(segments.front().max_abs_error <= 1e-6);
}

TEST_CASE("hot learned fits exponential family") {
    tsqc::compression::HotLearnedCompressor compressor(1e-8);
    compressor.reset("demo", "exp");
    for (int i = 0; i < 7; ++i) {
        const double t = static_cast<double>(i);
        compressor.append({t, 3.0 * std::exp(0.2 * t)});
    }

    const auto segments = compressor.finish_learned();
    REQUIRE(segments.size() == 1);
    REQUIRE(segments.front().kind == tsqc::compression::LearnedFunctionKind::Exponential);
    REQUIRE(close_to(compressor.evaluate(segments.front(), 3.0), 3.0 * std::exp(0.6)));
}

TEST_CASE("hot learned fits radical family") {
    tsqc::compression::HotLearnedCompressor compressor(1e-8);
    compressor.reset("demo", "radical");
    for (int i = 0; i < 8; ++i) {
        const double t = static_cast<double>(i);
        compressor.append({t, 4.0 * std::sqrt(t) + 2.0});
    }

    const auto segments = compressor.finish_learned();
    REQUIRE(segments.size() == 1);
    REQUIRE(segments.front().kind == tsqc::compression::LearnedFunctionKind::Radical);
    REQUIRE(segments.front().max_abs_error <= 1e-6);
}

TEST_CASE("hot learned falls back to multiple bounded segments") {
    tsqc::compression::HotLearnedCompressor compressor(0.25);
    compressor.reset("demo", "mixed");
    for (const auto& point : points_from_values({0.0, 1.0, 2.0, 20.0, 21.0, 22.0, -10.0, -9.0})) {
        compressor.append(point);
    }

    const auto segments = compressor.finish_learned();
    REQUIRE(segments.size() > 1);
    for (const auto& segment : segments) {
        REQUIRE(segment.max_abs_error <= compressor.hot_eps() + 1e-9);
    }
}
