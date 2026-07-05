#include "tsqc/compression/HotLearnedCompressor.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <utility>

namespace tsqc::compression {

namespace {

constexpr double kErrorTolerance = 1e-9;

bool acceptable(double error, double eps) {
    return std::isfinite(error) && error <= eps + kErrorTolerance;
}

std::size_t parameter_count(LearnedFunctionKind kind) noexcept {
    return kind == LearnedFunctionKind::Quadratic ? 3U : 2U;
}

std::size_t estimate_bits(LearnedFunctionKind kind, std::size_t point_count) {
    const std::size_t metadata_bits = 2U + 2U * 64U + 3U * 64U;
    const std::size_t timestamp_bits = 2U * 64U;
    const std::size_t params_bits = parameter_count(kind) * 64U;
    const std::size_t count_bits = 32U;
    return metadata_bits + timestamp_bits + params_bits + count_bits + point_count;
}

double eval_kind(LearnedFunctionKind kind, const std::vector<double>& params, double t) {
    switch (kind) {
    case LearnedFunctionKind::Linear:
        return params[0] * t + params[1];
    case LearnedFunctionKind::Quadratic:
        return params[0] * t * t + params[1] * t + params[2];
    case LearnedFunctionKind::Exponential:
        return params[0] * std::exp(params[1] * t);
    case LearnedFunctionKind::Radical:
        return params[0] * std::sqrt(std::max(0.0, t + params[2])) + params[1];
    }
    return 0.0;
}

std::vector<double> solve_linear_system(std::vector<std::vector<double>> matrix, std::vector<double> rhs) {
    const std::size_t n = rhs.size();
    for (std::size_t col = 0; col < n; ++col) {
        std::size_t pivot = col;
        for (std::size_t row = col + 1; row < n; ++row) {
            if (std::abs(matrix[row][col]) > std::abs(matrix[pivot][col])) {
                pivot = row;
            }
        }
        if (std::abs(matrix[pivot][col]) <= 1e-12) {
            return {};
        }
        if (pivot != col) {
            std::swap(matrix[pivot], matrix[col]);
            std::swap(rhs[pivot], rhs[col]);
        }
        const double divisor = matrix[col][col];
        for (std::size_t j = col; j < n; ++j) {
            matrix[col][j] /= divisor;
        }
        rhs[col] /= divisor;
        for (std::size_t row = 0; row < n; ++row) {
            if (row == col) {
                continue;
            }
            const double factor = matrix[row][col];
            for (std::size_t j = col; j < n; ++j) {
                matrix[row][j] -= factor * matrix[col][j];
            }
            rhs[row] -= factor * rhs[col];
        }
    }
    return rhs;
}

std::vector<double> least_squares(const std::vector<core::TimePoint>& points, const std::vector<std::vector<double>>& basis) {
    if (points.empty() || basis.empty()) {
        return {};
    }
    const std::size_t p = basis.front().size();
    std::vector<std::vector<double>> xtx(p, std::vector<double>(p, 0.0));
    std::vector<double> xty(p, 0.0);
    for (std::size_t i = 0; i < points.size(); ++i) {
        if (basis[i].size() != p) {
            return {};
        }
        for (std::size_t r = 0; r < p; ++r) {
            xty[r] += basis[i][r] * points[i].value;
            for (std::size_t c = 0; c < p; ++c) {
                xtx[r][c] += basis[i][r] * basis[i][c];
            }
        }
    }
    return solve_linear_system(std::move(xtx), std::move(xty));
}

LearnedSegment score_candidate(
    const std::vector<core::TimePoint>& points,
    LearnedFunctionKind kind,
    std::vector<double> params) {
    LearnedSegment segment;
    segment.kind = kind;
    segment.params = std::move(params);
    segment.point_count = points.size();
    segment.start_t = points.front().t;
    segment.end_t = points.back().t;
    segment.estimated_bits = estimate_bits(kind, points.size());
    segment.max_abs_error = 0.0;
    segment.residual_l2 = 0.0;
    segment.residual_sum = 0.0;
    double residual_abs_sum = 0.0;
    double function_energy = 0.0;
    segment.sum_y = 0.0;
    segment.min_y = points.front().value;
    segment.max_y = points.front().value;
    for (const auto& point : points) {
        const double predicted = eval_kind(kind, segment.params, point.t);
        if (!std::isfinite(predicted)) {
            segment.max_abs_error = std::numeric_limits<double>::infinity();
            segment.residual_l2 = std::numeric_limits<double>::infinity();
            return segment;
        }
        const double residual = point.value - predicted;
        segment.max_abs_error = std::max(segment.max_abs_error, std::abs(residual));
        segment.residual_l2 += residual * residual;
        segment.residual_sum += residual;
        segment.residual_dot_f += residual * predicted;
        residual_abs_sum += std::abs(residual);
        function_energy += predicted * predicted;
        segment.sum_y += point.value;
        segment.min_y = std::min(segment.min_y, point.value);
        segment.max_y = std::max(segment.max_y, point.value);
    }
    segment.residual_energy = segment.residual_l2;
    segment.residual_l2 = std::sqrt(segment.residual_energy);
    segment.function_l2 = std::sqrt(function_energy);
    constexpr double tiny = 1e-12;
    segment.orthogonality_ratio = segment.residual_l2 <= 1e-9 * (segment.function_l2 + 1.0)
                                      ? 0.0
                                      : std::abs(segment.residual_dot_f) /
                                            (segment.residual_l2 * segment.function_l2 + tiny);
    segment.epsilon_cancellation_ratio = std::abs(segment.residual_sum) / (residual_abs_sum + tiny);
    segment.mean_abs_error = residual_abs_sum / static_cast<double>(points.size());
    return segment;
}

bool better_model(const LearnedSegment& candidate, const LearnedSegment& current) {
    if (candidate.estimated_bits != current.estimated_bits) {
        return candidate.estimated_bits < current.estimated_bits;
    }
    if (std::abs(candidate.residual_l2 - current.residual_l2) > 1e-12) {
        return candidate.residual_l2 < current.residual_l2;
    }
    return static_cast<int>(candidate.kind) < static_cast<int>(current.kind);
}

std::vector<double> fit_linear_params(const std::vector<core::TimePoint>& points) {
    if (points.size() == 1) {
        return {0.0, points.front().value};
    }
    const bool same_t = std::all_of(points.begin(), points.end(), [&](const auto& point) {
        return std::abs(point.t - points.front().t) <= 1e-12;
    });
    if (same_t) {
        const double sum = std::accumulate(points.begin(), points.end(), 0.0, [](double total, const auto& point) {
            return total + point.value;
        });
        return {0.0, sum / static_cast<double>(points.size())};
    }
    std::vector<std::vector<double>> basis;
    basis.reserve(points.size());
    for (const auto& point : points) {
        basis.push_back({point.t, 1.0});
    }
    return least_squares(points, basis);
}

std::vector<double> fit_quadratic_params(const std::vector<core::TimePoint>& points) {
    if (points.size() < 3) {
        const auto linear = fit_linear_params(points);
        if (linear.empty()) {
            return {};
        }
        return {0.0, linear[0], linear[1]};
    }
    std::vector<std::vector<double>> basis;
    basis.reserve(points.size());
    for (const auto& point : points) {
        basis.push_back({point.t * point.t, point.t, 1.0});
    }
    return least_squares(points, basis);
}

std::vector<double> fit_exponential_params(const std::vector<core::TimePoint>& points) {
    std::vector<core::TimePoint> log_points;
    log_points.reserve(points.size());
    for (const auto& point : points) {
        if (point.value <= 0.0) {
            return {};
        }
        log_points.push_back({point.t, std::log(point.value)});
    }
    const auto log_fit = fit_linear_params(log_points);
    if (log_fit.empty()) {
        return {};
    }
    return {std::exp(log_fit[1]), log_fit[0]};
}

std::vector<double> fit_radical_params(const std::vector<core::TimePoint>& points) {
    const auto minmax_t = std::minmax_element(points.begin(), points.end(), [](const auto& lhs, const auto& rhs) {
        return lhs.t < rhs.t;
    });
    const double shift = minmax_t.first->t < 0.0 ? -minmax_t.first->t + 1e-9 : 0.0;
    std::vector<std::vector<double>> basis;
    basis.reserve(points.size());
    for (const auto& point : points) {
        basis.push_back({std::sqrt(std::max(0.0, point.t + shift)), 1.0});
    }
    auto params = least_squares(points, basis);
    if (params.empty()) {
        return {};
    }
    params.push_back(shift);
    return params;
}

} // namespace

bool HotColdPolicy::is_hot(std::size_t query_frequency) const noexcept {
    return query_frequency >= threshold;
}

HotLearnedCompressor::HotLearnedCompressor(double hot_eps, double alpha, double beta)
    : hot_eps_(hot_eps), alpha_(alpha), beta_(beta) {
    if (!std::isfinite(hot_eps) || hot_eps < 0.0) {
        throw std::invalid_argument("HotLearnedCompressor hot_eps must be finite and >= 0");
    }
    if (!std::isfinite(alpha) || !std::isfinite(beta) || alpha < 0.0 || beta < 0.0 || alpha + beta <= 0.0) {
        throw std::invalid_argument("HotLearnedCompressor alpha and beta must be finite, non-negative, and not both zero");
    }
    const double total = alpha_ + beta_;
    alpha_ /= total;
    beta_ /= total;
}

void HotLearnedCompressor::reset(std::string dataset_name, std::string series_id) {
    dataset_name_ = std::move(dataset_name);
    series_id_ = std::move(series_id);
    buffer_.clear();
    segments_.clear();
    has_last_t_ = false;
    last_t_ = 0.0;
    finished_ = false;
}

void HotLearnedCompressor::append(const core::TimePoint& point) {
    if (!std::isfinite(point.t) || !std::isfinite(point.value)) {
        throw std::invalid_argument("HotLearnedCompressor input points must be finite");
    }
    if (has_last_t_ && point.t < last_t_) {
        throw std::invalid_argument("HotLearnedCompressor requires non-decreasing timestamps");
    }
    has_last_t_ = true;
    last_t_ = point.t;
    finished_ = false;

    if (buffer_.empty()) {
        buffer_.push_back(point);
        return;
    }

    std::vector<core::TimePoint> trial = buffer_;
    trial.push_back(point);
    const auto trial_segment = fit_best(trial);
    if (acceptable(trial_segment.max_abs_error, hot_eps_)) {
        buffer_ = std::move(trial);
        return;
    }

    segments_.push_back(make_segment(buffer_));
    buffer_.clear();
    buffer_.push_back(point);
}

std::vector<core::Segment> HotLearnedCompressor::finish() {
    const auto learned = finish_learned();
    std::vector<core::Segment> result;
    result.reserve(learned.size());
    for (const auto& segment : learned) {
        result.push_back(to_linear_segment(segment));
    }
    return result;
}

std::vector<LearnedSegment> HotLearnedCompressor::finish_learned() {
    if (!finished_) {
        if (!buffer_.empty()) {
            segments_.push_back(make_segment(buffer_));
            buffer_.clear();
        }
        finished_ = true;
    }
    return segments_;
}

double HotLearnedCompressor::point_query(double t) const {
    const auto* segment = locate(t);
    return segment == nullptr ? 0.0 : evaluate(*segment, t);
}

double HotLearnedCompressor::evaluate(const LearnedSegment& segment, double t) const {
    return eval_kind(segment.kind, segment.params, t);
}

double HotLearnedCompressor::hot_eps() const noexcept {
    return hot_eps_;
}

double HotLearnedCompressor::alpha() const noexcept {
    return alpha_;
}

double HotLearnedCompressor::beta() const noexcept {
    return beta_;
}

const std::vector<LearnedSegment>& HotLearnedCompressor::learned_segments() const noexcept {
    return segments_;
}

const char* HotLearnedCompressor::kind_name(LearnedFunctionKind kind) noexcept {
    switch (kind) {
    case LearnedFunctionKind::Linear:
        return "Linear";
    case LearnedFunctionKind::Quadratic:
        return "Quadratic";
    case LearnedFunctionKind::Exponential:
        return "Exponential";
    case LearnedFunctionKind::Radical:
        return "Radical";
    }
    return "Unknown";
}

LearnedSegment HotLearnedCompressor::make_segment(const std::vector<core::TimePoint>& points) const {
    if (points.empty()) {
        return {};
    }
    const auto segment = fit_best(points);
    if (!acceptable(segment.max_abs_error, hot_eps_)) {
        throw std::runtime_error("Internal HotLearned invariant violated: accepted segment exceeds hot_eps");
    }
    return segment;
}

LearnedSegment HotLearnedCompressor::fit_best(const std::vector<core::TimePoint>& points) const {
    std::vector<LearnedSegment> candidates;
    candidates.reserve(4);

    const auto add_candidate = [&](LearnedFunctionKind kind, std::vector<double> params) {
        if (!params.empty()) {
            candidates.push_back(score_candidate(points, kind, std::move(params)));
        }
    };

    add_candidate(LearnedFunctionKind::Linear, fit_linear_params(points));
    add_candidate(LearnedFunctionKind::Quadratic, fit_quadratic_params(points));
    add_candidate(LearnedFunctionKind::Exponential, fit_exponential_params(points));
    add_candidate(LearnedFunctionKind::Radical, fit_radical_params(points));

    std::vector<LearnedSegment> bounded;
    for (const auto& candidate : candidates) {
        if (acceptable(candidate.max_abs_error, hot_eps_)) {
            bounded.push_back(candidate);
        }
    }
    if (!bounded.empty()) {
        const auto mae_minmax = std::minmax_element(bounded.begin(), bounded.end(), [](const auto& lhs, const auto& rhs) {
            return lhs.mean_abs_error < rhs.mean_abs_error;
        });
        const auto bits_minmax = std::minmax_element(bounded.begin(), bounded.end(), [](const auto& lhs, const auto& rhs) {
            return lhs.estimated_bits < rhs.estimated_bits;
        });
        const double min_mae = mae_minmax.first->mean_abs_error;
        const double mae_span = mae_minmax.second->mean_abs_error - min_mae;
        const double min_bits = static_cast<double>(bits_minmax.first->estimated_bits);
        const double bits_span = static_cast<double>(bits_minmax.second->estimated_bits) - min_bits;
        return *std::min_element(bounded.begin(), bounded.end(), [&](const auto& lhs, const auto& rhs) {
            const auto model_score = [&](const auto& model) {
                const double normalized_mae = mae_span <= 1e-12 ? 0.0 : (model.mean_abs_error - min_mae) / mae_span;
                const double normalized_bits = bits_span <= 1e-12
                                                   ? 0.0
                                                   : (static_cast<double>(model.estimated_bits) - min_bits) / bits_span;
                return alpha_ * normalized_mae + beta_ * normalized_bits;
            };
            const double lhs_score = model_score(lhs);
            const double rhs_score = model_score(rhs);
            if (std::abs(lhs_score - rhs_score) > 1e-12) {
                return lhs_score < rhs_score;
            }
            return better_model(lhs, rhs);
        });
    }
    return *std::min_element(candidates.begin(), candidates.end(), [](const auto& lhs, const auto& rhs) {
        if (std::abs(lhs.max_abs_error - rhs.max_abs_error) > 1e-12) {
            return lhs.max_abs_error < rhs.max_abs_error;
        }
        return better_model(lhs, rhs);
    });
}

core::Segment HotLearnedCompressor::to_linear_segment(const LearnedSegment& learned) const {
    core::Segment segment(learned.start_t, learned.end_t, 0.0, evaluate(learned, learned.start_t), learned.point_count);
    segment.function_params = learned.params;
    switch (learned.kind) {
    case LearnedFunctionKind::Linear:
        segment.function_kind = core::SegmentFunctionKind::Linear;
        break;
    case LearnedFunctionKind::Quadratic:
        segment.function_kind = core::SegmentFunctionKind::Quadratic;
        break;
    case LearnedFunctionKind::Exponential:
        segment.function_kind = core::SegmentFunctionKind::Exponential;
        break;
    case LearnedFunctionKind::Radical:
        segment.function_kind = core::SegmentFunctionKind::Radical;
        break;
    }
    if (learned.end_t > learned.start_t) {
        const double start_y = evaluate(learned, learned.start_t);
        const double end_y = evaluate(learned, learned.end_t);
        segment.a = (end_y - start_y) / (learned.end_t - learned.start_t);
        segment.b = start_y - segment.a * learned.start_t;
    }
    segment.epsilon_inf = learned.max_abs_error;
    segment.error_l2 = learned.residual_l2;
    segment.compression_error_l2 = learned.residual_l2;
    segment.gamma_sum = learned.residual_sum;
    segment.residual_sum = learned.residual_sum;
    segment.residual_l2 = learned.residual_l2;
    segment.residual_energy = learned.residual_energy;
    segment.residual_dot_f = learned.residual_dot_f;
    segment.function_l2 = learned.function_l2;
    segment.orthogonality_ratio = learned.orthogonality_ratio;
    segment.epsilon_cancellation_ratio = learned.epsilon_cancellation_ratio;
    segment.sum_y = learned.sum_y;
    segment.min_y = learned.min_y;
    segment.max_y = learned.max_y;
    segment.total_error_upper_bound = learned.max_abs_error;
    return segment;
}

const LearnedSegment* HotLearnedCompressor::locate(double t) const {
    auto it = std::find_if(segments_.begin(), segments_.end(), [t](const auto& segment) {
        return segment.start_t <= t && t <= segment.end_t;
    });
    if (it != segments_.end()) {
        return &*it;
    }
    return nullptr;
}

} // namespace tsqc::compression
