#include "tsqc/benchmark/MetricsCollector.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <utility>

namespace tsqc::benchmark {

core::Metrics MetricsCollector::collect(
    const core::TimeSeries& series,
    double eps,
    const std::vector<core::Segment>& hot_segments,
    const std::vector<core::Segment>& effective_segments,
    double cold_eps,
    const alignment::AlignmentResult& alignment_result,
    alignment::AlignmentStrategy alignment_strategy,
    double matching_distance,
    std::size_t matching_rank,
    std::string query_type,
    const std::vector<double>& truth,
    const std::vector<double>& approximate,
    double raw_query_time_ms,
    double compressed_query_time_ms) const {
    core::Metrics metrics;
    metrics.dataset_name = series.dataset_name();
    metrics.series_id = series.series_id();
    metrics.eps = eps;
    metrics.raw_points = series.size();
    metrics.segment_count = hot_segments.size();
    metrics.cold_eps = cold_eps;
    metrics.alignment_mode = alignment::to_string(alignment_result.report.mode);
    metrics.alignment_strategy = alignment::to_string(alignment_strategy);
    metrics.alignment_step = alignment_result.report.estimated_step;
    metrics.is_regular_interval = alignment_result.report.is_regular_interval;
    metrics.has_duplicate_timestamps = alignment_result.report.has_duplicate_timestamps;
    metrics.has_missing_grid_points = alignment_result.report.has_missing_grid_points;
    metrics.avg_timestamp_gap = alignment_result.report.avg_timestamp_gap;
    metrics.max_timestamp_gap = alignment_result.report.max_timestamp_gap;
    metrics.hot_segment_count = hot_segments.size();
    metrics.cold_segment_count = effective_segments.size();
    metrics.cold_merge_ratio = static_cast<double>(metrics.hot_segment_count) /
                               static_cast<double>(std::max<std::size_t>(metrics.cold_segment_count, 1));
    const double raw_bytes = static_cast<double>(series.size() * sizeof(double) * 2);
    const double memory_segment_bytes = static_cast<double>(std::max<std::size_t>(hot_segments.size() * sizeof(core::Segment), 1));
    constexpr double logical_segment_bytes = sizeof(double) * 2.0 + sizeof(std::uint32_t);
    const double logical_total_bytes = std::max(static_cast<double>(hot_segments.size()) * logical_segment_bytes, 1.0);
    const double cold_memory_segment_bytes =
        static_cast<double>(std::max<std::size_t>(effective_segments.size() * sizeof(core::Segment), 1));
    const double cold_logical_total_bytes = std::max(static_cast<double>(effective_segments.size()) * logical_segment_bytes, 1.0);
    metrics.memory_compression_ratio = raw_bytes / memory_segment_bytes;
    metrics.logical_compression_ratio = raw_bytes / logical_total_bytes;
    metrics.compression_ratio = metrics.logical_compression_ratio;
    metrics.compressed_bytes_per_point = series.empty() ? 0.0 : logical_total_bytes / static_cast<double>(series.size());
    metrics.cold_logical_compression_ratio = raw_bytes / cold_logical_total_bytes;
    metrics.cold_memory_compression_ratio = raw_bytes / cold_memory_segment_bytes;

    /* 压缩误差上界来自热段中记录的最大无穷范数误差。
       这里按段数放大后再除以点数，形成平均意义上的工程上界。 */
    double sum_l2 = 0.0;
    double sum_gamma = 0.0;
    double max_epsilon = 0.0;
    for (const auto& segment : hot_segments) {
        sum_l2 += segment.error_l2;
        sum_gamma += segment.gamma_sum;
        max_epsilon = std::max(max_epsilon, segment.epsilon_inf);
    }
    if (!hot_segments.empty()) {
        metrics.avg_segment_error_l2 = sum_l2 / static_cast<double>(hot_segments.size());
        metrics.avg_segment_gamma_sum = sum_gamma / static_cast<double>(hot_segments.size());
    }
    metrics.avg_plato_upper_bound = static_cast<double>(hot_segments.size()) * max_epsilon;

    double cold_max_epsilon = 0.0;
    for (const auto& segment : effective_segments) {
        cold_max_epsilon = std::max(cold_max_epsilon, segment.epsilon_inf);
    }
    metrics.cold_avg_plato_upper_bound = static_cast<double>(effective_segments.size()) * cold_max_epsilon;
    const double point_count = static_cast<double>(std::max<std::size_t>(series.size(), 1));
    metrics.avg_alignment_error_bound = alignment_result.alignment_error_sum / point_count;
    metrics.max_alignment_error_bound = alignment_result.alignment_error_max;
    metrics.avg_compression_error_bound = metrics.avg_plato_upper_bound / point_count;
    metrics.avg_cold_merge_error_bound = std::max(0.0, metrics.cold_avg_plato_upper_bound - metrics.avg_plato_upper_bound) / point_count;
    /* 总误差上界由对齐误差、压缩误差、冷层额外误差和查询观测误差共同组成。 */
    metrics.avg_total_error_bound =
        metrics.avg_alignment_error_bound + metrics.avg_compression_error_bound + metrics.avg_cold_merge_error_bound;
    metrics.query_type = std::move(query_type);
    metrics.query_count = std::min(truth.size(), approximate.size());
    metrics.raw_query_time_ms = raw_query_time_ms;
    metrics.compressed_query_time_ms = compressed_query_time_ms;

    constexpr double tiny = 1e-12;
    double sum_relative_error = 0.0;
    double max_relative_error = 0.0;
    double sum_absolute_error = 0.0;
    double max_absolute_error = 0.0;
    /* 查询误差以 Raw Scan 为参考值，逐个查询计算绝对误差和相对误差。 */
    for (std::size_t i = 0; i < metrics.query_count; ++i) {
        double absolute_error = std::abs(truth[i] - approximate[i]);
        if (!std::isfinite(absolute_error)) {
            absolute_error = 0.0;
        }
        const double denom = std::max(std::abs(truth[i]), tiny);
        double relative_error = absolute_error / denom;
        if (!std::isfinite(relative_error)) {
            relative_error = 0.0;
        }
        sum_absolute_error += absolute_error;
        max_absolute_error = std::max(max_absolute_error, absolute_error);
        sum_relative_error += relative_error;
        max_relative_error = std::max(max_relative_error, relative_error);
    }

    if (metrics.query_count != 0) {
        metrics.mean_absolute_error = sum_absolute_error / static_cast<double>(metrics.query_count);
        metrics.max_absolute_error = max_absolute_error;
        metrics.mean_relative_error = sum_relative_error / static_cast<double>(metrics.query_count);
        metrics.max_relative_error = max_relative_error;
    }
    metrics.cold_avg_mean_absolute_error = metrics.mean_absolute_error;
    metrics.cold_avg_max_absolute_error = metrics.max_absolute_error;
    metrics.cold_query_speedup = raw_query_time_ms / std::max(compressed_query_time_ms, tiny);
    metrics.avg_query_error_bound = metrics.mean_absolute_error;
    metrics.matching_distance = matching_distance;
    metrics.matching_rank = matching_rank;
    metrics.avg_total_error_bound += metrics.avg_query_error_bound;
    const double scale = query_type == "range_sum" ? static_cast<double>(std::max<std::size_t>(metrics.query_count, 1)) : 1.0;
    const double alignment_bound = metrics.avg_alignment_error_bound * scale;
    const double compression_bound = metrics.avg_compression_error_bound * scale;
    const double cold_bound = metrics.avg_cold_merge_error_bound * scale;
    const double query_bound = metrics.avg_query_error_bound * scale;
    const double total_bound = alignment_bound + compression_bound + cold_bound + query_bound;
    if (query_type == "point_query") {
        metrics.point_alignment_error_bound = alignment_bound;
        metrics.point_total_error_bound = total_bound;
    } else if (query_type == "range_sum") {
        metrics.range_sum_alignment_error_bound = alignment_bound;
        metrics.range_sum_total_error_bound = total_bound;
    } else if (query_type == "range_avg") {
        metrics.range_avg_alignment_error_bound = alignment_bound;
        metrics.range_avg_total_error_bound = total_bound;
    }

    return metrics;
}

} // namespace tsqc::benchmark
