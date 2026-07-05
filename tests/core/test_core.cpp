#include "catch2_compat.hpp"

#include "tsqc/core/Segment.hpp"
#include "tsqc/core/TimePoint.hpp"
#include "tsqc/core/TimeSeries.hpp"

TEST_CASE("core objects can be constructed") {
    tsqc::core::TimePoint point(1.0, 2.0);
    REQUIRE(point.t == 1.0);
    REQUIRE(point.value == 2.0);

    tsqc::core::TimeSeries series("demo", "s1");
    series.add_point(point);
    REQUIRE(series.size() == 1);
    REQUIRE(series.dataset_name() == "demo");

    tsqc::core::Segment segment(1.0, 2.0, 3.0, 4.0, 2);
    REQUIRE(segment.eval(2.0) == 10.0);
}
