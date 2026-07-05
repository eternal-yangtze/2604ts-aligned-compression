#include "catch2_compat.hpp"

#include <cmath>

#include "tsqc/compression/ColdSegmentMerger.hpp"
#include "tsqc/query/CompressedQueryEngine.hpp"

namespace {

tsqc::core::Segment make_segment(double start_t, double end_t, double a, double b, std::size_t count) {
    tsqc::core::Segment segment(start_t, end_t, a, b, count);
    const double start_y = segment.eval(start_t);
    const double end_y = segment.eval(end_t);
    segment.sum_y = start_y + (end_t == start_t ? 0.0 : end_y);
    segment.min_y = std::min(start_y, end_y);
    segment.max_y = std::max(start_y, end_y);
    return segment;
}

} // namespace

TEST_CASE("cold segment merger merges adjacent segments with the same trend") {
    std::vector<tsqc::core::Segment> hot_segments{
        make_segment(0.0, 1.0, 2.0, 1.0, 2),
        make_segment(1.0, 2.0, 2.0, 1.0, 2),
    };

    tsqc::compression::CompressionConfig config;
    config.enable_cold_merge = true;
    config.cold_eps = 1e-9;

    tsqc::compression::ColdSegmentMerger merger;
    const auto cold_segments = merger.merge(hot_segments, config);

    REQUIRE(cold_segments.size() == 1);
    REQUIRE(cold_segments.front().point_count == 4);
    REQUIRE(std::abs(cold_segments.front().a - 2.0) <= 1e-9);
}

TEST_CASE("cold segment merger keeps segments when merged error exceeds cold eps") {
    std::vector<tsqc::core::Segment> hot_segments{
        make_segment(0.0, 1.0, 0.0, 0.0, 2),
        make_segment(1.0, 2.0, 10.0, -10.0, 2),
    };

    tsqc::compression::CompressionConfig config;
    config.enable_cold_merge = true;
    config.cold_eps = 0.01;

    tsqc::compression::ColdSegmentMerger merger;
    const auto cold_segments = merger.merge(hot_segments, config);

    REQUIRE(cold_segments.size() == 2);
}

TEST_CASE("cold segment merger disabled returns hot segments") {
    std::vector<tsqc::core::Segment> hot_segments{
        make_segment(0.0, 1.0, 1.0, 0.0, 2),
        make_segment(1.0, 2.0, 1.0, 0.0, 2),
    };

    tsqc::compression::CompressionConfig config;
    config.enable_cold_merge = false;

    tsqc::compression::ColdSegmentMerger merger;
    const auto cold_segments = merger.merge(hot_segments, config);

    REQUIRE(cold_segments.size() == hot_segments.size());
}

TEST_CASE("compressed queries work after cold merge") {
    std::vector<tsqc::core::Segment> hot_segments{
        make_segment(0.0, 1.0, 1.0, 1.0, 2),
        make_segment(1.0, 2.0, 1.0, 1.0, 2),
    };

    tsqc::compression::CompressionConfig config;
    config.enable_cold_merge = true;
    config.cold_eps = 1e-9;

    tsqc::compression::ColdSegmentMerger merger;
    const auto cold_segments = merger.merge(hot_segments, config);
    tsqc::query::CompressedQueryEngine engine(cold_segments);

    REQUIRE(cold_segments.size() == 1);
    REQUIRE(std::isfinite(engine.point_query(1.5)));
    REQUIRE(std::isfinite(engine.range_sum(0.0, 2.0)));
    REQUIRE(std::isfinite(engine.range_avg(0.0, 2.0)));
}

TEST_CASE("cold segment merger handles empty single and nonfinite inputs defensively") {
    tsqc::compression::CompressionConfig config;
    config.enable_cold_merge = true;
    tsqc::compression::ColdSegmentMerger merger;

    REQUIRE(merger.merge({}, config).empty());

    std::vector<tsqc::core::Segment> one{make_segment(0.0, 0.0, 0.0, 1.0, 1)};
    REQUIRE(merger.merge(one, config).size() == 1);

    std::vector<tsqc::core::Segment> bad{
        make_segment(0.0, 1.0, 1.0, 0.0, 2),
        make_segment(std::nan(""), 2.0, 1.0, 0.0, 2),
    };
    REQUIRE(merger.merge(bad, config).size() == 2);
}
