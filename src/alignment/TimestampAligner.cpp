#include "tsqc/alignment/TimestampAligner.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "tsqc/alignment/TimestampAlignmentDetector.hpp"

namespace tsqc::alignment {

std::pair<core::TimeSeries, AlignmentResult> TimestampAligner::align(
    const core::TimeSeries& series,
    const AlignmentOptions& options) const {
    AlignmentResult result;
    bool monotonic = true;
    auto points = normalize_points(series.points(), options, monotonic);

    core::TimeSeries output(series.dataset_name(), series.series_id());
    TimestampAlignmentDetector detector;

    if (points.empty()) {
        result.report = detector.detect(output, options.alignment_step);
        result.report.is_monotonic = monotonic;
        return {output, result};
    }

    core::TimeSeries normalized(series.dataset_name(), series.series_id());
    for (const auto& point : points) {
        normalized.add_point(point);
    }
    result.report = detector.detect(normalized, options.alignment_step);
    result.report.is_monotonic = result.report.is_monotonic && monotonic;

    /* 用户选择 none 时只返回规范化后的序列，不进行插值或网格重建。 */
    if (options.strategy == AlignmentStrategy::None || points.size() <= 1) {
        result.report.aligned_point_count = points.size();
        for (const auto& point : points) {
            output.add_point(point);
        }
        return {output, result};
    }

    const double step = estimate_step(points, options.alignment_step);
    if (step <= 0.0 || !std::isfinite(step)) {
        for (const auto& point : points) {
            output.add_point(point);
        }
        return {output, result};
    }

    const double start = points.front().t;
    const double end = points.back().t;
    const std::size_t count = static_cast<std::size_t>(std::floor((end - start) / step + 0.5)) + 1;
    result.report.aligned_point_count = count;
    result.report.estimated_step = step;

    /* 在估计出的规则网格上逐点重采样，并累积每个新点由对齐策略带来的误差上界。 */
    for (std::size_t i = 0; i < count; ++i) {
        const double t = (i + 1 == count) ? end : start + static_cast<double>(i) * step;
        const auto info = align_at(points, t, options.strategy, options.max_alignment_gap);
        output.add_point({info.aligned_t, info.aligned_value});
        result.alignment_error_sum += info.alignment_error_bound;
        result.alignment_error_max = std::max(result.alignment_error_max, info.alignment_error_bound);
        result.alignment_error_l2 += info.alignment_error_bound * info.alignment_error_bound;
    }
    result.alignment_error_l2 = std::sqrt(result.alignment_error_l2);
    result.report.mode = result.alignment_error_max > 0.0 || result.report.mode == TimestampAlignmentMode::Unaligned
                             ? TimestampAlignmentMode::Unaligned
                             : TimestampAlignmentMode::Aligned;
    return {output, result};
}

std::vector<core::TimePoint> TimestampAligner::normalize_points(
    const std::vector<core::TimePoint>& points,
    const AlignmentOptions& options,
    bool& monotonic) {
    monotonic = true;
    std::vector<core::TimePoint> normalized;
    normalized.reserve(points.size());
    for (std::size_t i = 0; i < points.size(); ++i) {
        if (i > 0 && points[i].t < points[i - 1].t) {
            monotonic = false;
        }
        if (!std::isfinite(points[i].t) || !std::isfinite(points[i].value)) {
            continue;
        }
        normalized.push_back(points[i]);
    }

    /* 非单调时间戳会破坏后续流式压缩的输入假设，因此必须在这里按策略处理。 */
    if (!monotonic) {
        if (options.disorder_policy == TimestampDisorderPolicy::Reject) {
            throw std::runtime_error("Non-monotonic timestamps rejected by policy");
        }
        if (options.disorder_policy == TimestampDisorderPolicy::Sort) {
            std::stable_sort(normalized.begin(), normalized.end(), [](const auto& lhs, const auto& rhs) {
                return lhs.t < rhs.t;
            });
        } else {
            std::vector<core::TimePoint> filtered;
            for (const auto& point : normalized) {
                if (filtered.empty() || point.t >= filtered.back().t) {
                    filtered.push_back(point);
                }
            }
            normalized = std::move(filtered);
        }
    }

    /* 默认去重是为了避免同一时间戳对应多个值时影响插值和段定位。 */
    if (!options.allow_duplicate_timestamps) {
        std::vector<core::TimePoint> deduped;
        for (const auto& point : normalized) {
            if (deduped.empty() || point.t != deduped.back().t) {
                deduped.push_back(point);
            }
        }
        normalized = std::move(deduped);
    }
    return normalized;
}

double TimestampAligner::estimate_step(const std::vector<core::TimePoint>& points, double requested_step) {
    if (requested_step > 0.0) {
        return requested_step;
    }
    double min_gap = 0.0;
    for (std::size_t i = 1; i < points.size(); ++i) {
        const double gap = points[i].t - points[i - 1].t;
        if (gap > 0.0 && (min_gap == 0.0 || gap < min_gap)) {
            min_gap = gap;
        }
    }
    return min_gap;
}

AlignedPointInfo TimestampAligner::align_at(
    const std::vector<core::TimePoint>& points,
    double t,
    AlignmentStrategy strategy,
    double max_alignment_gap) {
    AlignedPointInfo info;
    info.aligned_t = t;
    const auto upper = std::lower_bound(points.begin(), points.end(), t, [](const auto& point, double value) {
        return point.t < value;
    });

    if (upper == points.begin()) {
        info.source_left_t = info.source_right_t = upper->t;
        info.source_left_value = info.source_right_value = upper->value;
        info.aligned_value = upper->value;
        return info;
    }
    if (upper == points.end()) {
        const auto& point = points.back();
        info.source_left_t = info.source_right_t = point.t;
        info.source_left_value = info.source_right_value = point.value;
        info.aligned_value = point.value;
        return info;
    }
    if (upper->t == t) {
        info.source_left_t = info.source_right_t = upper->t;
        info.source_left_value = info.source_right_value = upper->value;
        info.aligned_value = upper->value;
        return info;
    }

    const auto& right = *upper;
    const auto& left = *(upper - 1);
    info.source_left_t = left.t;
    info.source_right_t = right.t;
    info.source_left_value = left.value;
    info.source_right_value = right.value;
    const double gap = right.t - left.t;
    if (max_alignment_gap > 0.0 && gap > max_alignment_gap) {
        info.aligned_value = std::abs(t - left.t) <= std::abs(right.t - t) ? left.value : right.value;
        info.alignment_error_bound = std::abs(right.value - left.value);
        return info;
    }

    /* nearest 直接选择最近原始点；linear 和 plato 都使用线性插值生成对齐值。 */
    if (strategy == AlignmentStrategy::Nearest) {
        info.aligned_value = std::abs(t - left.t) <= std::abs(right.t - t) ? left.value : right.value;
    } else {
        const double ratio = gap <= 0.0 ? 0.0 : (t - left.t) / gap;
        info.aligned_value = left.value + ratio * (right.value - left.value);
    }

    info.local_slope_bound = gap <= 0.0 ? 0.0 : std::abs(right.value - left.value) / gap;
    info.time_offset_bound = std::min(std::abs(t - left.t), std::abs(right.t - t));
    /* plato 策略在插值值之外额外记录一个工程化上界，供后续 Metrics 汇总。 */
    if (strategy == AlignmentStrategy::PlatoStyleBounded) {
        info.alignment_error_bound =
            std::max(std::abs(info.aligned_value - left.value), std::abs(info.aligned_value - right.value));
        info.alignment_error_bound =
            std::max(info.alignment_error_bound, info.local_slope_bound * info.time_offset_bound);
    }
    return info;
}

} // namespace tsqc::alignment
