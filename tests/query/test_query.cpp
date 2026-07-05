#include "catch2_compat.hpp"

#include "tsqc/query/CompressedQueryEngine.hpp"

TEST_CASE("compressed query engine can evaluate a point") {
    tsqc::core::Segment segment(0.0, 10.0, 2.0, 1.0, 11);
    segment.sum_y = 10.0;

    tsqc::query::CompressedQueryEngine engine({segment});
    REQUIRE(engine.point_query(2.0) == 5.0);
    REQUIRE(engine.range_sum(0.0, 10.0) == 10.0);
}
