#include "catch2_compat.hpp"

#include "tsqc/matching/WholeSequenceMatcher.hpp"

TEST_CASE("whole sequence matcher returns top one nearest compressed sequence") {
    tsqc::core::Segment q(0.0, 2.0, 1.0, 0.0, 3);
    tsqc::core::Segment near(0.0, 2.0, 1.0, 0.1, 3);
    tsqc::core::Segment far(0.0, 2.0, 5.0, 10.0, 3);

    tsqc::matching::WholeSequenceMatcher matcher;
    std::vector<tsqc::matching::SequenceCandidate> candidates{
        {"toy", "far", {far}},
        {"toy", "near", {near}},
    };

    const auto result = matcher.top1({q}, candidates);
    REQUIRE(result.rank == 1);
    REQUIRE(result.series_id == "near");
    REQUIRE(result.distance >= 0.0);
}
