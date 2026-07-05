#include "tsqc/compression/ColdSegmentMerger.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>

namespace tsqc::compression {

std::vector<core::Segment> ColdSegmentMerger::merge(
    const std::vector<core::Segment>& hot_segments,
    const CompressionConfig& config) const {
    if (!config.enable_cold_merge || hot_segments.size() < config.cold_min_segments) {
        return hot_segments;
    }

    /* 贪心扫描热段：当前 group 与下一个热段可合并时继续扩展，
       否则关闭 group 并输出一个冷层段。 */
    std::vector<core::Segment> cold_segments;
    std::vector<core::Segment> group;
    for (const auto& segment : hot_segments) {
        if (group.empty()) {
            group.push_back(segment);
            continue;
        }

        if (can_merge(group, segment, config)) {
            group.push_back(segment);
        } else {
            cold_segments.push_back(merge_group(group));
            group.clear();
            group.push_back(segment);
        }
    }

    if (!group.empty()) {
        cold_segments.push_back(merge_group(group));
    }
    return cold_segments;
}

core::Segment ColdSegmentMerger::merge_group(const std::vector<core::Segment>& group) const {
    if (group.empty()) {
        return {};
    }
    if (group.size() == 1) {
        return group.front();
    }

    /* 冷层不持有原始点，因此用热段端点重构近似点，再对整个 group 重新拟合。 */
    const auto points = reconstruct_endpoint_points(group);
    const auto [a, b] = fitter_.fit(points);
    core::Segment segment(group.front().start_t, group.back().end_t, a, b, 0);

    bool first = true;
    for (const auto& item : group) {
        segment.point_count += item.point_count;
        segment.sum_y += item.sum_y;
        segment.alignment_error_sum += item.alignment_error_sum;
        segment.alignment_error_max = std::max(segment.alignment_error_max, item.alignment_error_max);
        segment.alignment_error_l2 += item.alignment_error_l2 * item.alignment_error_l2;
        segment.compression_error_l2 += item.compression_error_l2 * item.compression_error_l2;
        segment.min_y = first ? item.min_y : std::min(segment.min_y, item.min_y);
        segment.max_y = first ? item.max_y : std::max(segment.max_y, item.max_y);
        segment.alignment_mode = item.alignment_mode;
        first = false;
    }
    segment.alignment_error_l2 = std::sqrt(segment.alignment_error_l2);
    segment.compression_error_l2 = std::sqrt(segment.compression_error_l2);

    segment.epsilon_inf = error_tracker_.max_abs_error(points, a, b);
    segment.error_l2 = error_tracker_.l2_error(points, a, b);
    segment.cold_merge_error_l2 = segment.error_l2;
    segment.gamma_sum = error_tracker_.gamma_sum(points, a, b);
    double residual_abs_sum = 0.0;
    double function_energy = 0.0;
    for (const auto& point : points) {
        const double predicted = a * point.t + b;
        const double residual = point.value - predicted;
        segment.residual_sum += residual;
        segment.residual_energy += residual * residual;
        segment.residual_dot_f += residual * predicted;
        residual_abs_sum += std::abs(residual);
        function_energy += predicted * predicted;
    }
    segment.residual_l2 = std::sqrt(segment.residual_energy);
    segment.function_l2 = std::sqrt(function_energy);
    constexpr double tiny = 1e-12;
    segment.orthogonality_ratio = segment.residual_l2 <= 1e-9 * (segment.function_l2 + 1.0)
                                      ? 0.0
                                      : std::abs(segment.residual_dot_f) /
                                            (segment.residual_l2 * segment.function_l2 + tiny);
    segment.epsilon_cancellation_ratio = std::abs(segment.residual_sum) / (residual_abs_sum + tiny);
    segment.total_error_upper_bound = segment.epsilon_inf + segment.alignment_error_max;
    return segment;
}

bool ColdSegmentMerger::can_merge(
    const std::vector<core::Segment>& group,
    const core::Segment& next,
    const CompressionConfig& config) const {
    if (group.empty()) {
        return true;
    }
    const auto& last = group.back();
    if (!std::isfinite(next.start_t) || !std::isfinite(next.end_t) || next.start_t < last.end_t) {
        return false;
    }

    std::vector<core::Segment> trial = group;
    trial.push_back(next);
    const auto points = reconstruct_endpoint_points(trial);
    const auto [a, b] = fitter_.fit(points);
    const double epsilon_inf = error_tracker_.max_abs_error(points, a, b);
    /* cold_eps 是硬约束：合并后的端点重构误差超过阈值时不允许合并。 */
    if (!std::isfinite(epsilon_inf) || epsilon_inf > config.cold_eps + 1e-9) {
        return false;
    }

    const double l2 = error_tracker_.l2_error(points, a, b);
    /* L2 和 gamma 是可选约束，只有用户显式设置非负阈值时才参与判定。 */
    if (config.cold_l2_limit >= 0.0 && l2 > config.cold_l2_limit + 1e-9) {
        return false;
    }

    const double gamma = error_tracker_.gamma_sum(points, a, b);
    if (config.cold_gamma_limit >= 0.0 && gamma > config.cold_gamma_limit + 1e-9) {
        return false;
    }

    return true;
}

std::vector<core::TimePoint> ColdSegmentMerger::reconstruct_endpoint_points(const std::vector<core::Segment>& group) {
    // Cold-layer merge currently uses segment endpoint reconstruction as an
    // engineering approximation when raw points are not retained in the archive
    // layer. The merged segment error fields are recomputed over these
    // reconstructed endpoint points.
    std::vector<core::TimePoint> points;
    points.reserve(group.size() * 2);
    for (const auto& segment : group) {
        points.push_back({segment.start_t, segment.eval(segment.start_t)});
        if (segment.end_t != segment.start_t) {
            points.push_back({segment.end_t, segment.eval(segment.end_t)});
        }
    }
    std::sort(points.begin(), points.end(), [](const auto& lhs, const auto& rhs) {
        return lhs.t < rhs.t;
    });
    return points;
}

} // namespace tsqc::compression
