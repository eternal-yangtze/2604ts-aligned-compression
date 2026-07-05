#include "catch2_compat.hpp"

#include "tsqc/query/PlatoQueryErrorEngine.hpp"

TEST_CASE("aligned plato query has zero alignment bound") {
    tsqc::core::Segment segment(0.0, 2.0, 1.0, 0.0, 3);
    segment.epsilon_inf = 0.1;
    tsqc::query::PlatoQueryErrorEngine engine({segment});
    REQUIRE(engine.point_query(1.0).alignment_error_bound == 0.0);
}

TEST_CASE("unaligned plato query exposes positive alignment bound") {
    tsqc::core::Segment segment(0.0, 2.0, 1.0, 0.0, 3);
    segment.epsilon_inf = 0.1;
    segment.alignment_error_max = 0.4;
    segment.alignment_error_sum = 0.8;
    tsqc::query::PlatoQueryErrorEngine engine({segment});
    REQUIRE(engine.point_query(1.0).alignment_error_bound > 0.0);
    REQUIRE(engine.range_sum(0.0, 2.0).alignment_error_bound > 0.0);
    REQUIRE(engine.range_avg(0.0, 2.0).alignment_error_bound > 0.0);
}
