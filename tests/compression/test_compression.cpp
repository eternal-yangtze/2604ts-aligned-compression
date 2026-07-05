#include "catch2_compat.hpp"

#include <cmath>
#include <stdexcept>
#include <vector>

#include "tsqc/compression/ErrorTracker.hpp"
#include "tsqc/compression/LeastSquaresFitter.hpp"
#include "tsqc/compression/StreamingPLACompressor.hpp"

namespace {

bool close_to(double lhs, double rhs, double tolerance = 1e-9) {
    return std::abs(lhs - rhs) <= tolerance;
}

std::vector<tsqc::core::TimePoint> make_linear_points(double a, double b, int n) {
    std::vector<tsqc::core::TimePoint> points;
    for (int i = 0; i < n; ++i) {
        const double t = static_cast<double>(i);
        points.push_back({t, a * t + b});
    }
    return points;
}

} // namespace

TEST_CASE("least squares fits y equals 2t plus 1") {
    const auto points = make_linear_points(2.0, 1.0, 8);
    tsqc::compression::LeastSquaresFitter fitter;
    const auto [a, b] = fitter.fit(points);
    REQUIRE(close_to(a, 2.0));
    REQUIRE(close_to(b, 1.0));
}

TEST_CASE("least squares handles a single point") {
    tsqc::compression::LeastSquaresFitter fitter;
    const auto [a, b] = fitter.fit({{5.0, 42.0}});
    REQUIRE(close_to(a, 0.0));
    REQUIRE(close_to(b, 42.0));
}

TEST_CASE("least squares handles constant series") {
    std::vector<tsqc::core::TimePoint> points{{0.0, 3.0}, {1.0, 3.0}, {2.0, 3.0}, {3.0, 3.0}};
    tsqc::compression::LeastSquaresFitter fitter;
    const auto [a, b] = fitter.fit(points);
    REQUIRE(close_to(a, 0.0));
    REQUIRE(close_to(b, 3.0));
}

TEST_CASE("error tracker computes max absolute error") {
    std::vector<tsqc::core::TimePoint> points{{0.0, 1.0}, {1.0, 4.0}, {2.0, 5.0}};
    tsqc::compression::ErrorTracker tracker;
    REQUIRE(close_to(tracker.max_abs_error(points, 2.0, 1.0), 1.0));
}

TEST_CASE("streaming compressor uses few segments when eps is large") {
    tsqc::compression::StreamingPLACompressor compressor(0.01);
    compressor.reset("demo", "s1");
    compressor.append({0.0, 1.0});
    compressor.append({1.0, 2.0});
    const auto segments = compressor.finish();
    REQUIRE(segments.size() == 1);
}

TEST_CASE("streaming compressor creates more segments when eps is small") {
    tsqc::compression::StreamingPLACompressor compressor(0.1);
    compressor.reset("demo", "zigzag");
    compressor.append({0.0, 0.0});
    compressor.append({1.0, 10.0});
    compressor.append({2.0, 0.0});
    compressor.append({3.0, 10.0});
    compressor.append({4.0, 0.0});

    const auto segments = compressor.finish();
    REQUIRE(segments.size() > 1);
    for (const auto& segment : segments) {
        REQUIRE(segment.epsilon_inf <= compressor.eps() + 1e-9);
    }
}

TEST_CASE("perfectly linear sequence with eps zero is one segment") {
    tsqc::compression::StreamingPLACompressor compressor(0.0);
    compressor.reset("demo", "linear");
    for (const auto& point : make_linear_points(2.0, 1.0, 20)) {
        compressor.append(point);
    }

    const auto segments = compressor.finish();
    REQUIRE(segments.size() == 1);
    REQUIRE(segments.front().epsilon_inf <= 1e-9);
    REQUIRE(close_to(segments.front().a, 2.0));
    REQUIRE(close_to(segments.front().b, 1.0));
}

TEST_CASE("all emitted segments satisfy epsilon invariant") {
    tsqc::compression::StreamingPLACompressor compressor(0.5);
    compressor.reset("demo", "mixed");
    const std::vector<tsqc::core::TimePoint> points{
        {0.0, 0.0},
        {1.0, 1.0},
        {2.0, 2.0},
        {3.0, 10.0},
        {4.0, 11.0},
        {5.0, 12.0},
        {6.0, -4.0},
        {7.0, -3.0},
    };
    for (const auto& point : points) {
        compressor.append(point);
    }

    for (const auto& segment : compressor.finish()) {
        REQUIRE(segment.epsilon_inf <= compressor.eps() + 1e-9);
    }
}

TEST_CASE("out of order timestamps throw") {
    tsqc::compression::StreamingPLACompressor compressor(0.1);
    compressor.reset("demo", "bad");
    compressor.append({2.0, 1.0});

    bool threw = false;
    try {
        compressor.append({1.0, 2.0});
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    REQUIRE(threw);
}
