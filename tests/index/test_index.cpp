#include "catch2_compat.hpp"

#include "tsqc/index/SegmentIndex.hpp"

TEST_CASE("segment index locates a point") {
    std::vector<tsqc::core::Segment> segments;
    segments.emplace_back(0.0, 10.0, 1.0, 0.0, 11);

    tsqc::index::SegmentIndex index(segments);
    REQUIRE(index.locate_point(5.0).has_value());
    REQUIRE(!index.locate_point(20.0).has_value());
}
