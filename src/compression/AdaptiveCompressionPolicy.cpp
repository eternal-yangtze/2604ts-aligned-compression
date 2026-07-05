#include "tsqc/compression/AdaptiveCompressionPolicy.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace tsqc::compression {

namespace {

AdaptivePolicyWeights normalized_weights(AdaptivePolicyWeights weights) {
    if (!std::isfinite(weights.query_frequency) || !std::isfinite(weights.update_frequency) ||
        !std::isfinite(weights.volatility) || !std::isfinite(weights.reconstruction_error) ||
        weights.query_frequency < 0.0 || weights.update_frequency < 0.0 ||
        weights.volatility < 0.0 || weights.reconstruction_error < 0.0) {
        throw std::invalid_argument("Adaptive policy weights must be finite and non-negative");
    }
    const double total = weights.query_frequency + weights.update_frequency +
                         weights.volatility + weights.reconstruction_error;
    if (total <= 0.0) {
        throw std::invalid_argument("Adaptive policy weights must not all be zero");
    }
    weights.query_frequency /= total;
    weights.update_frequency /= total;
    weights.volatility /= total;
    weights.reconstruction_error /= total;
    return weights;
}

} // namespace

AdaptiveCompressionPolicy::AdaptiveCompressionPolicy(
    AdaptivePolicyWeights weights,
    double threshold)
    : weights_(normalized_weights(weights)), threshold_(threshold) {
    if (!std::isfinite(threshold) || threshold < 0.0 || threshold > 1.0) {
        throw std::invalid_argument("Adaptive policy threshold must be in [0, 1]");
    }
}

AdaptivePolicyDecision AdaptiveCompressionPolicy::decide(const AdaptivePolicyInput& input) const {
    AdaptivePolicyDecision decision;
    decision.score.query_frequency_score = saturating_score(input.query_frequency, 10.0);
    decision.score.update_frequency_score = saturating_score(input.update_frequency, 1.0);
    decision.score.volatility_score = saturating_score(volatility(input.recent_points), 0.1);
    decision.score.reconstruction_error_score = saturating_score(input.current_mae, 0.01);
    decision.score.final_score =
        weights_.query_frequency * decision.score.query_frequency_score +
        weights_.update_frequency * decision.score.update_frequency_score +
        weights_.volatility * decision.score.volatility_score +
        weights_.reconstruction_error * decision.score.reconstruction_error_score;
    decision.use_hot_learned = decision.score.final_score > threshold_;
    return decision;
}

double AdaptiveCompressionPolicy::volatility(const std::vector<core::TimePoint>& points) const noexcept {
    if (points.size() < 2) {
        return 0.0;
    }
    double total = 0.0;
    std::size_t count = 0;
    for (std::size_t i = 1; i < points.size(); ++i) {
        const double difference = std::abs(points[i].value - points[i - 1].value);
        if (std::isfinite(difference)) {
            total += difference;
            ++count;
        }
    }
    return count == 0 ? 0.0 : total / static_cast<double>(count);
}

const AdaptivePolicyWeights& AdaptiveCompressionPolicy::weights() const noexcept {
    return weights_;
}

double AdaptiveCompressionPolicy::threshold() const noexcept {
    return threshold_;
}

double AdaptiveCompressionPolicy::saturating_score(double value, double scale) noexcept {
    if (!std::isfinite(value) || value <= 0.0) {
        return 0.0;
    }
    return value / (value + scale);
}

AdaptiveWeightUpdater::AdaptiveWeightUpdater(
    AdaptivePolicyWeights initial,
    double alpha)
    : weights_(normalized_weights(initial)), alpha_(alpha) {
    if (!std::isfinite(alpha) || alpha <= 0.0 || alpha > 1.0) {
        throw std::invalid_argument("AdaptiveWeightUpdater alpha must be in (0, 1]");
    }
}

const AdaptivePolicyWeights& AdaptiveWeightUpdater::observe(
    double hot_mae,
    double pla_mae,
    double hot_logical_ratio,
    double pla_logical_ratio) {
    constexpr double tiny = 1e-12;
    const double accuracy_gain = (pla_mae - hot_mae) / std::max(std::abs(pla_mae), tiny);
    const double compression_gain =
        (pla_logical_ratio - hot_logical_ratio) / std::max(std::abs(pla_logical_ratio), tiny);
    const double observed_gain = std::clamp(0.7 * accuracy_gain + 0.3 * compression_gain, -1.0, 1.0);
    ewma_gain_ = alpha_ * observed_gain + (1.0 - alpha_) * ewma_gain_;

    const double adjustment = alpha_ * ewma_gain_;
    weights_.query_frequency = std::max(0.05, weights_.query_frequency + adjustment);
    weights_.reconstruction_error = std::max(0.05, weights_.reconstruction_error + adjustment);
    weights_.update_frequency = std::max(0.05, weights_.update_frequency - adjustment * 0.5);
    weights_.volatility = std::max(0.05, weights_.volatility - adjustment * 0.5);
    normalize();
    return weights_;
}

const AdaptivePolicyWeights& AdaptiveWeightUpdater::weights() const noexcept {
    return weights_;
}

double AdaptiveWeightUpdater::ewma_gain() const noexcept {
    return ewma_gain_;
}

void AdaptiveWeightUpdater::normalize() noexcept {
    const double total = weights_.query_frequency + weights_.update_frequency +
                         weights_.volatility + weights_.reconstruction_error;
    weights_.query_frequency /= total;
    weights_.update_frequency /= total;
    weights_.volatility /= total;
    weights_.reconstruction_error /= total;
}

} // namespace tsqc::compression
