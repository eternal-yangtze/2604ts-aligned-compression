#include "catch2_compat.hpp"

#include <cmath>

#include "tsqc/compression/HotLearnedCompressor.hpp"

TEST_CASE("hot learned point query reads learned segments directly") {
    tsqc::compression::HotLearnedCompressor compressor(1e-8);
    compressor.reset("demo", "quadratic");
    for (int i = 0; i < 8; ++i) {
        const double t = static_cast<double>(i);
        compressor.append({t, t * t + 1.0});
    }
    compressor.finish_learned();

    REQUIRE(std::abs(compressor.point_query(5.0) - 26.0) <= 1e-6);
}

TEST_CASE("hot learned point query returns zero outside segment range") {
    tsqc::compression::HotLearnedCompressor compressor(0.0);
    compressor.reset("demo", "one");
    compressor.append({1.0, 10.0});
    compressor.finish_learned();

    REQUIRE(std::abs(compressor.point_query(0.0)) <= 1e-12);
    REQUIRE(std::abs(compressor.point_query(2.0)) <= 1e-12);
}

TEST_CASE("hot learned evaluate supports all function kinds") {
    tsqc::compression::HotLearnedCompressor compressor(0.1);

    tsqc::compression::LearnedSegment linear;
    linear.kind = tsqc::compression::LearnedFunctionKind::Linear;
    linear.params = {2.0, 1.0};
    REQUIRE(std::abs(compressor.evaluate(linear, 3.0) - 7.0) <= 1e-12);

    tsqc::compression::LearnedSegment quadratic;
    quadratic.kind = tsqc::compression::LearnedFunctionKind::Quadratic;
    quadratic.params = {1.0, 2.0, 3.0};
    REQUIRE(std::abs(compressor.evaluate(quadratic, 2.0) - 11.0) <= 1e-12);

    tsqc::compression::LearnedSegment exponential;
    exponential.kind = tsqc::compression::LearnedFunctionKind::Exponential;
    exponential.params = {3.0, 0.5};
    REQUIRE(std::abs(compressor.evaluate(exponential, 2.0) - 3.0 * std::exp(1.0)) <= 1e-12);

    tsqc::compression::LearnedSegment radical;
    radical.kind = tsqc::compression::LearnedFunctionKind::Radical;
    radical.params = {4.0, 2.0, 0.0};
    REQUIRE(std::abs(compressor.evaluate(radical, 9.0) - 14.0) <= 1e-12);
}
