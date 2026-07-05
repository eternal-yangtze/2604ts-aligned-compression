#include "catch2_compat.hpp"

#include <cmath>

#include "tsqc/query/PlatoQueryErrorEngine.hpp"

namespace {

tsqc::core::Segment make_residual_segment() {
    tsqc::core::Segment segment(0.0, 2.0, 2.0, 1.0, 3);
    segment.epsilon_inf = 0.2;
    segment.residual_sum = 0.1;
    segment.residual_energy = 0.09;
    segment.residual_l2 = 0.3;
    segment.function_l2 = std::sqrt(35.0);
    segment.residual_dot_f = 0.1;
    segment.orthogonality_ratio = std::abs(segment.residual_dot_f) /
                                  (segment.residual_l2 * segment.function_l2 + 1e-12);
    segment.epsilon_cancellation_ratio = 0.2;
    return segment;
}

} // namespace

TEST_CASE("plato point query returns error breakdown") {
    auto segment = make_residual_segment();
    segment.alignment_error_max = 0.05;
    segment.cold_merge_error_l2 = 0.02;
    tsqc::query::PlatoQueryErrorEngine engine({segment});

    const auto result = engine.point_query(1.0);
    REQUIRE(std::abs(result.query_value - 3.0) <= 1e-12);
    REQUIRE(result.compression_error_bound == 0.2);
    REQUIRE(result.alignment_error_bound == 0.05);
    REQUIRE(result.cold_error_bound == 0.02);
    REQUIRE(result.total_error_bound >= 0.27);
}

TEST_CASE("plato full range sum uses stored residual sum") {
    const auto segment = make_residual_segment();
    tsqc::query::PlatoQueryErrorEngine engine({segment});

    const auto result = engine.range_sum(0.0, 2.0);
    REQUIRE(std::abs(result.query_value - 9.1) <= 1e-9);
    REQUIRE(result.estimated_point_count == 3);
    REQUIRE(result.plato_residual_bound == 0.0);
}

TEST_CASE("plato range average scales value and bound") {
    const auto segment = make_residual_segment();
    tsqc::query::PlatoQueryErrorEngine engine({segment});

    const auto sum = engine.range_sum(0.0, 2.0);
    const auto avg = engine.range_avg(0.0, 2.0);
    REQUIRE(std::abs(avg.query_value - sum.query_value / 3.0) <= 1e-12);
    REQUIRE(std::abs(avg.total_error_bound - sum.total_error_bound / 3.0) <= 1e-12);
}

TEST_CASE("plato total bound covers observed point error") {
    const auto segment = make_residual_segment();
    tsqc::query::PlatoQueryErrorEngine engine({segment});
    const auto result = engine.point_query(0.0);
    const double observed_value = 1.2;
    REQUIRE(std::abs(observed_value - result.query_value) <= result.total_error_bound + 1e-12);
}
