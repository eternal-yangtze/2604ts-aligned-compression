#include "tsqc/compression/StreamingPLACompressor.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <utility>

namespace tsqc::compression {

namespace {

constexpr double kErrorTolerance = 1e-9;

bool acceptable(double epsilon_inf, double eps) {
    return std::isfinite(epsilon_inf) && epsilon_inf <= eps + kErrorTolerance;
}

} // namespace

StreamingPLACompressor::StreamingPLACompressor(double eps) : eps_(eps) {
    if (!std::isfinite(eps) || eps < 0.0) {
        throw std::invalid_argument("StreamingPLACompressor eps must be finite and >= 0");
    }
}

void StreamingPLACompressor::reset(std::string dataset_name, std::string series_id) {
    dataset_name_ = std::move(dataset_name);
    series_id_ = std::move(series_id);
    buffer_.clear();
    segments_.clear();
    has_last_t_ = false;
    last_t_ = 0.0;
}

void StreamingPLACompressor::append(const core::TimePoint& point) {
    if (!std::isfinite(point.t) || !std::isfinite(point.value)) {
        throw std::invalid_argument("StreamingPLACompressor input points must be finite");
    }
    if (has_last_t_ && point.t < last_t_) {
        throw std::invalid_argument("StreamingPLACompressor requires non-decreasing timestamps");
    }
    has_last_t_ = true;
    last_t_ = point.t;

    if (buffer_.empty()) {
        buffer_.push_back(point);
        return;
    }

    /* 尝试把新点加入当前段，并重新拟合最小二乘直线。
       只有 trial 段的最大绝对误差仍满足 eps 时，当前段才继续增长。 */
    std::vector<core::TimePoint> trial = buffer_;
    trial.push_back(point);
    const auto [trial_a, trial_b] = fitter_.fit(trial);
    const double trial_error = error_tracker_.max_abs_error(trial, trial_a, trial_b);
    if (acceptable(trial_error, eps_)) {
        buffer_ = std::move(trial);
        return;
    }

    /* 新点导致误差超过 eps，当前 buffer 被关闭为一个热段。
       新段从上一段末点开始，保证相邻段在时间上连续。 */
    core::Segment closed = make_segment(buffer_);
    if (!acceptable(closed.epsilon_inf, eps_)) {
        throw std::runtime_error("Internal PLA invariant violated: accepted segment exceeds eps");
    }
    segments_.push_back(closed);

    const core::TimePoint previous_last = buffer_.back();
    buffer_.clear();
    buffer_.push_back(previous_last);
    buffer_.push_back(point);

    const auto [a, b] = fitter_.fit(buffer_);
    const double epsilon = error_tracker_.max_abs_error(buffer_, a, b);
    if (!acceptable(epsilon, eps_)) {
        // A two-point segment should be exactly linear for finite inputs. This is a
        // defensive fallback for pathological floating-point cases.
        segments_.push_back(make_segment({previous_last}));
        buffer_.clear();
        buffer_.push_back(point);
    }
}

std::vector<core::Segment> StreamingPLACompressor::finish() {
    std::vector<core::Segment> result = segments_;
    if (!buffer_.empty()) {
        result.push_back(make_segment(buffer_));
    }
    return result;
}

double StreamingPLACompressor::eps() const noexcept {
    return eps_;
}

core::Segment StreamingPLACompressor::make_segment(const std::vector<core::TimePoint>& points) const {
    if (points.empty()) {
        return {};
    }

    /* 生成 Segment 时统一写入误差、残差、点数和 sum_y 等摘要，
       压缩态查询和误差统计后续都只依赖这些摘要字段。 */
    const auto [fit_a, fit_b] = fitter_.fit(points);
    core::Segment segment(points.front().t, points.back().t, fit_a, fit_b, points.size());
    segment.epsilon_inf = error_tracker_.max_abs_error(points, fit_a, fit_b);
    segment.error_l2 = error_tracker_.l2_error(points, fit_a, fit_b);
    segment.compression_error_l2 = segment.error_l2;
    segment.gamma_sum = error_tracker_.gamma_sum(points, fit_a, fit_b);
    double residual_abs_sum = 0.0;
    double function_energy = 0.0;
    for (const auto& point : points) {
        const double predicted = fit_a * point.t + fit_b;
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
    segment.sum_y = std::accumulate(points.begin(), points.end(), 0.0, [](double sum, const core::TimePoint& p) {
        return sum + p.value;
    });
    const auto minmax = std::minmax_element(points.begin(), points.end(), [](const auto& lhs, const auto& rhs) {
        return lhs.value < rhs.value;
    });
    segment.min_y = minmax.first->value;
    segment.max_y = minmax.second->value;
    return segment;
}

} // namespace tsqc::compression
