#include "catch2_compat.hpp"

#include <cmath>
#include <stdexcept>

#include "tsqc/compression/HotLearnedCompressor.hpp"

TEST_CASE("hot cold policy classifies by query frequency") {
    tsqc::compression::HotColdPolicy policy;
    policy.threshold = 5;

    REQUIRE(!policy.is_hot(4));
    REQUIRE(policy.is_hot(5));
    REQUIRE(policy.is_hot(8));
}

TEST_CASE("hot learned produces legacy segments for metrics compatibility") {
    tsqc::compression::HotLearnedCompressor compressor(1e-8);
    compressor.reset("demo", "linear");
    for (int i = 0; i < 6; ++i) {
        const double t = static_cast<double>(i);
        compressor.append({t, 2.0 * t + 1.0});
    }

    const auto segments = compressor.finish();
    REQUIRE(segments.size() == 1);
    REQUIRE(std::abs(segments.front().eval(4.0) - 9.0) <= 1e-6);
    REQUIRE(segments.front().epsilon_inf <= 1e-6);
}

TEST_CASE("hot learned rejects out of order timestamps") {
    tsqc::compression::HotLearnedCompressor compressor(0.1);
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

TEST_CASE("hot learned estimated bits prefer two parameter exact models") {
    tsqc::compression::HotLearnedCompressor compressor(1e-8);
    compressor.reset("demo", "linear");
    for (int i = 0; i < 10; ++i) {
        const double t = static_cast<double>(i);
        compressor.append({t, 5.0 * t - 3.0});
    }

    const auto segments = compressor.finish_learned();
    REQUIRE(segments.size() == 1);
    REQUIRE(segments.front().kind == tsqc::compression::LearnedFunctionKind::Linear);
    REQUIRE(segments.front().params.size() == 2);
}
