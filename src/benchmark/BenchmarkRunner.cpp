#include "tsqc/benchmark/BenchmarkRunner.hpp"

#include <chrono>
#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

#include "tsqc/alignment/TimestampAligner.hpp"
#include "tsqc/alignment/MultiSourceAlignment.hpp"
#include "tsqc/benchmark/MetricsCollector.hpp"
#include "tsqc/benchmark/QueryGenerator.hpp"
#include "tsqc/compression/ColdSegmentMerger.hpp"
#include "tsqc/compression/StreamingPLACompressor.hpp"
#include "tsqc/io/DatasetLoader.hpp"
#include "tsqc/matching/WholeSequenceMatcher.hpp"
#include "tsqc/query/CompressedQueryEngine.hpp"
#include "tsqc/query/TruthQueryEngine.hpp"

namespace tsqc::benchmark {

namespace {

template <typename QueryContainer, typename Fn>
std::pair<std::vector<double>, double> run_timed(const QueryContainer& queries, Fn fn) {
    std::vector<double> values;
    values.reserve(queries.size());
    const auto start = std::chrono::steady_clock::now();
    for (const auto& query : queries) {
        values.push_back(fn(query));
    }
    const auto end = std::chrono::steady_clock::now();
    return {values, std::chrono::duration<double, std::milli>(end - start).count()};
}

void attach_alignment_error(
    std::vector<core::Segment>& segments,
    const alignment::AlignmentResult& alignment_result) {
    const double total_points = static_cast<double>(std::max<std::size_t>(alignment_result.report.aligned_point_count, 1));
    for (auto& segment : segments) {
        const double ratio = static_cast<double>(segment.point_count) / total_points;
        segment.alignment_error_sum = alignment_result.alignment_error_sum * ratio;
        segment.alignment_error_max = alignment_result.alignment_error_max;
        segment.alignment_error_l2 = alignment_result.alignment_error_l2 * std::sqrt(std::max(0.0, ratio));
        segment.alignment_mode = alignment_result.report.mode;
        segment.total_error_upper_bound = segment.epsilon_inf + segment.alignment_error_max;
    }
}

} // namespace

std::vector<core::Metrics> BenchmarkRunner::run(const config::ExperimentConfig& config) const {
    if (config.multi_source) {
        io::DatasetLoader loader;
        io::DatasetLoadOptions load_options;
        load_options.max_series = config.max_series;
        load_options.max_points_per_series = config.max_points_per_series;
        load_options.include_datasets = config.include_datasets;
        load_options.exclude_datasets = config.exclude_datasets;
        const auto groups = loader.load_multisource(config.data_dir, load_options);

        QueryGenerator generator(config.seed);
        MetricsCollector collector;
        alignment::MultiSourceAlignmentDetector detector;
        alignment::MultiSourceAligner aligner;
        const auto grid = alignment::parse_alignment_grid(config.alignment_grid);
        std::vector<core::Metrics> all_metrics;
        loaded_series_count_ = 0;
        processed_series_count_ = 0;

        for (const auto& group : groups) {
            loaded_series_count_ += group.sources.size();
            const auto before = detector.detect(group);

            alignment::MultiSourceAlignmentOutput aligned_output;
            if (config.alignment_strategy != alignment::AlignmentStrategy::None && !before.is_group_aligned) {
                aligned_output = aligner.align(group, config.alignment_strategy, grid, config.max_alignment_gap);
            } else {
                aligned_output.before = before;
                aligned_output.after = before;
                for (const auto& source : group.sources) {
                    alignment::MultiSourceAlignedSeries wrapped;
                    wrapped.source = source;
                    wrapped.alignment_result.report.original_point_count = source.series.size();
                    wrapped.alignment_result.report.aligned_point_count = source.series.size();
                    wrapped.alignment_result.report.mode = before.is_group_aligned
                                                               ? alignment::TimestampAlignmentMode::Aligned
                                                               : alignment::TimestampAlignmentMode::Unaligned;
                    aligned_output.sources.push_back(std::move(wrapped));
                }
            }

            for (const auto& aligned_source : aligned_output.sources) {
                const auto& series = aligned_source.source.series;
                if (series.empty()) {
                    continue;
                }

                compression::StreamingPLACompressor compressor(config.eps);
                compressor.reset(series.dataset_name(), series.series_id());
                for (const auto& point : series.points()) {
                    compressor.append(point);
                }
                auto hot_segments = compressor.finish();
                if (hot_segments.empty()) {
                    continue;
                }
                attach_alignment_error(hot_segments, aligned_source.alignment_result);
                auto segments = hot_segments;
                const double effective_cold_eps = config.cold_eps >= 0.0 ? config.cold_eps : config.eps * 2.0;
                if (config.enable_cold_merge) {
                    compression::CompressionConfig compression_config;
                    compression_config.eps = config.eps;
                    compression_config.enable_cold_merge = true;
                    compression_config.cold_eps = effective_cold_eps;
                    compression_config.cold_l2_limit = config.cold_l2_limit;
                    compression_config.cold_gamma_limit = config.cold_gamma_limit;
                    compression_config.cold_min_segments = config.cold_min_segments;
                    compression::ColdSegmentMerger merger;
                    segments = merger.merge(hot_segments, compression_config);
                }
                ++processed_series_count_;

                query::TruthQueryEngine truth_engine(series);
                query::CompressedQueryEngine compressed_engine(segments);
                const auto point_queries = generator.make_point_queries(series, config.query_count);
                const auto range_queries = generator.make_range_queries(series, config.query_count, config.min_points_per_range);

                auto attach_multisource_fields = [&](core::Metrics& metrics) {
                    metrics.scenario_id = aligned_source.source.scenario_id;
                    metrics.alignment_group = aligned_source.source.alignment_group;
                    metrics.source_id = aligned_source.source.source_id;
                    metrics.sensor_type = aligned_source.source.sensor_type;
                    metrics.is_group_aligned_before = aligned_output.before.is_group_aligned;
                    metrics.is_group_aligned_after = aligned_output.after.is_group_aligned;
                    metrics.shared_grid_ratio_before = aligned_output.before.shared_grid_ratio;
                    metrics.shared_grid_ratio_after = aligned_output.after.shared_grid_ratio;
                    metrics.alignment_grid = alignment::to_string(grid);
                    metrics.group_alignment_error_bound = aligned_source.alignment_result.alignment_error_max;
                };

                const auto [truth_points, raw_point_ms] = run_timed(point_queries, [&](double q) {
                    return truth_engine.point_query(q);
                });
                const auto [compressed_points, compressed_point_ms] = run_timed(point_queries, [&](double q) {
                    return compressed_engine.point_query(q);
                });
                auto point_metrics = collector.collect(
                    series,
                    config.eps,
                    hot_segments,
                    segments,
                    effective_cold_eps,
                    aligned_source.alignment_result,
                    config.alignment_strategy,
                    0.0,
                    0,
                    "point_query",
                    truth_points,
                    compressed_points,
                    raw_point_ms,
                    compressed_point_ms);
                attach_multisource_fields(point_metrics);
                all_metrics.push_back(point_metrics);

                const auto [truth_sums, raw_sum_ms] = run_timed(range_queries, [&](const core::QueryRange& q) {
                    return truth_engine.range_sum(q.l, q.r);
                });
                const auto [compressed_sums, compressed_sum_ms] = run_timed(range_queries, [&](const core::QueryRange& q) {
                    return compressed_engine.range_sum(q.l, q.r);
                });
                auto sum_metrics = collector.collect(
                    series,
                    config.eps,
                    hot_segments,
                    segments,
                    effective_cold_eps,
                    aligned_source.alignment_result,
                    config.alignment_strategy,
                    0.0,
                    0,
                    "range_sum",
                    truth_sums,
                    compressed_sums,
                    raw_sum_ms,
                    compressed_sum_ms);
                attach_multisource_fields(sum_metrics);
                all_metrics.push_back(sum_metrics);

                const auto [truth_avgs, raw_avg_ms] = run_timed(range_queries, [&](const core::QueryRange& q) {
                    return truth_engine.range_avg(q.l, q.r);
                });
                const auto [compressed_avgs, compressed_avg_ms] = run_timed(range_queries, [&](const core::QueryRange& q) {
                    return compressed_engine.range_avg(q.l, q.r);
                });
                auto avg_metrics = collector.collect(
                    series,
                    config.eps,
                    hot_segments,
                    segments,
                    effective_cold_eps,
                    aligned_source.alignment_result,
                    config.alignment_strategy,
                    0.0,
                    0,
                    "range_avg",
                    truth_avgs,
                    compressed_avgs,
                    raw_avg_ms,
                    compressed_avg_ms);
                attach_multisource_fields(avg_metrics);
                all_metrics.push_back(avg_metrics);
            }
        }

        return all_metrics;
    }

    io::DatasetLoader loader;
    io::DatasetLoadOptions load_options;
    load_options.max_series = config.max_series;
    load_options.max_points_per_series = config.max_points_per_series;
    load_options.include_datasets = config.include_datasets;
    load_options.exclude_datasets = config.exclude_datasets;
    const auto series_list = loader.load(config.data_dir, load_options);
    loaded_series_count_ = series_list.size();
    processed_series_count_ = 0;

    QueryGenerator generator(config.seed);
    MetricsCollector collector;
    std::vector<core::Metrics> all_metrics;
    std::vector<matching::SequenceCandidate> matching_candidates;
    matching::WholeSequenceMatcher matcher;

    for (const auto& raw_series : series_list) {
        if (raw_series.empty()) {
            continue;
        }

        alignment::AlignmentOptions alignment_options;
        alignment_options.strategy = config.alignment_strategy;
        alignment_options.reference = config.alignment_reference;
        alignment_options.disorder_policy = config.timestamp_disorder_policy;
        alignment_options.alignment_step = config.alignment_step;
        alignment_options.max_alignment_gap = config.max_alignment_gap;
        alignment_options.allow_duplicate_timestamps = config.allow_duplicate_timestamps;
        /* 对齐是压缩前的唯一时间轴规范化入口。
           若 strategy 为 none，则 aligner 只做有限值、单调性和重复时间戳处理。 */
        alignment::TimestampAligner aligner;
        const auto [series, alignment_result] = aligner.align(raw_series, alignment_options);
        if (series.empty()) {
            continue;
        }

        /* 热层在线压缩：按 eps 约束生成 PLA 段，后续冷合并不会再访问原始点。 */
        compression::StreamingPLACompressor compressor(config.eps);
        compressor.reset(series.dataset_name(), series.series_id());
        for (const auto& point : series.points()) {
            compressor.append(point);
        }
        auto hot_segments = compressor.finish();
        if (hot_segments.empty()) {
            continue;
        }
        attach_alignment_error(hot_segments, alignment_result);
        auto segments = hot_segments;
        const double effective_cold_eps = config.cold_eps >= 0.0 ? config.cold_eps : config.eps * 2.0;
        /* 冷层合并是可选阶段，仅在命令行启用时执行。 */
        if (config.enable_cold_merge) {
            compression::CompressionConfig compression_config;
            compression_config.eps = config.eps;
            compression_config.enable_cold_merge = true;
            compression_config.cold_eps = effective_cold_eps;
            compression_config.cold_l2_limit = config.cold_l2_limit;
            compression_config.cold_gamma_limit = config.cold_gamma_limit;
            compression_config.cold_min_segments = config.cold_min_segments;
            compression::ColdSegmentMerger merger;
            segments = merger.merge(hot_segments, compression_config);
        }
        ++processed_series_count_;

        double matching_distance = 0.0;
        std::size_t matching_rank = 0;
        if (config.enable_whole_sequence_matching) {
            const auto match = matcher.top1(segments, matching_candidates);
            matching_distance = match.distance;
            matching_rank = match.rank;
        }

        /* Raw 与 Compressed 使用相同查询集合，确保误差和耗时比较来自同一 workload。 */
        query::TruthQueryEngine truth_engine(series);
        query::CompressedQueryEngine compressed_engine(segments);

        const auto point_queries = generator.make_point_queries(series, config.query_count);
        const auto range_queries = generator.make_range_queries(series, config.query_count, config.min_points_per_range);

        const auto [truth_points, raw_point_ms] = run_timed(point_queries, [&](double q) {
            return truth_engine.point_query(q);
        });
        const auto [compressed_points, compressed_point_ms] = run_timed(point_queries, [&](double q) {
            return compressed_engine.point_query(q);
        });
        all_metrics.push_back(collector.collect(
            series,
            config.eps,
            hot_segments,
            segments,
            effective_cold_eps,
            alignment_result,
            config.alignment_strategy,
            matching_distance,
            matching_rank,
            "point_query",
            truth_points,
            compressed_points,
            raw_point_ms,
            compressed_point_ms));

        const auto [truth_sums, raw_sum_ms] = run_timed(range_queries, [&](const core::QueryRange& q) {
            return truth_engine.range_sum(q.l, q.r);
        });
        const auto [compressed_sums, compressed_sum_ms] = run_timed(range_queries, [&](const core::QueryRange& q) {
            return compressed_engine.range_sum(q.l, q.r);
        });
        all_metrics.push_back(collector.collect(
            series,
            config.eps,
            hot_segments,
            segments,
            effective_cold_eps,
            alignment_result,
            config.alignment_strategy,
            matching_distance,
            matching_rank,
            "range_sum",
            truth_sums,
            compressed_sums,
            raw_sum_ms,
            compressed_sum_ms));

        const auto [truth_avgs, raw_avg_ms] = run_timed(range_queries, [&](const core::QueryRange& q) {
            return truth_engine.range_avg(q.l, q.r);
        });
        const auto [compressed_avgs, compressed_avg_ms] = run_timed(range_queries, [&](const core::QueryRange& q) {
            return compressed_engine.range_avg(q.l, q.r);
        });
        all_metrics.push_back(collector.collect(
            series,
            config.eps,
            hot_segments,
            segments,
            effective_cold_eps,
            alignment_result,
            config.alignment_strategy,
            matching_distance,
            matching_rank,
            "range_avg",
            truth_avgs,
            compressed_avgs,
            raw_avg_ms,
            compressed_avg_ms));

        if (config.enable_whole_sequence_matching) {
            matching_candidates.push_back({series.dataset_name(), series.series_id(), segments});
        }
    }

    return all_metrics;
}

std::size_t BenchmarkRunner::loaded_series_count() const noexcept {
    return loaded_series_count_;
}

std::size_t BenchmarkRunner::processed_series_count() const noexcept {
    return processed_series_count_;
}

} // namespace tsqc::benchmark
