#include "catch2_compat.hpp"

#include <cmath>

#include "tsqc/alignment/TimestampAligner.hpp"
#include "tsqc/compression/ColdSegmentMerger.hpp"
#include "tsqc/compression/StreamingPLACompressor.hpp"
#include "tsqc/query/CompressedQueryEngine.hpp"

TEST_CASE("alignment and cold merge query path exposes bounded segments") {
    tsqc::core::TimeSeries series("toy", "s1");
    series.add_point({0.0, 0.0});
    series.add_point({1.0, 1.0});
    series.add_point({3.0, 3.0});

    tsqc::alignment::TimestampAligner aligner;
    tsqc::alignment::AlignmentOptions options;
    options.strategy = tsqc::alignment::AlignmentStrategy::PlatoStyleBounded;
    options.alignment_step = 1.0;
    const auto [aligned, alignment_result] = aligner.align(series, options);

    tsqc::compression::StreamingPLACompressor compressor(0.0);
    compressor.reset(aligned.dataset_name(), aligned.series_id());
    for (const auto& point : aligned.points()) {
        compressor.append(point);
    }
    auto hot_segments = compressor.finish();
    for (auto& segment : hot_segments) {
        segment.alignment_error_max = alignment_result.alignment_error_max;
        segment.total_error_upper_bound = segment.epsilon_inf + segment.alignment_error_max;
    }

    tsqc::compression::CompressionConfig config;
    config.enable_cold_merge = true;
    config.cold_eps = 0.1;
    tsqc::compression::ColdSegmentMerger merger;
    const auto cold_segments = merger.merge(hot_segments, config);

    tsqc::query::CompressedQueryEngine engine(cold_segments);
    REQUIRE(std::isfinite(engine.point_query(2.0)));
    REQUIRE(std::isfinite(engine.range_sum(0.0, 3.0)));
    REQUIRE(std::isfinite(engine.range_avg(0.0, 3.0)));
    REQUIRE(!cold_segments.empty());
    REQUIRE(cold_segments.front().total_error_upper_bound >= 0.0);
}
