#pragma once

#include <vector>

#include "tsqc/core/TimePoint.hpp"

namespace tsqc::compression {

struct CompressionPolicyScore {
    double query_frequency_score{0.0};
    double update_frequency_score{0.0};
    double volatility_score{0.0};
    double reconstruction_error_score{0.0};
    double final_score{0.0};
};

struct AdaptivePolicyWeights {
    double query_frequency{0.4};
    double update_frequency{0.2};
    double volatility{0.2};
    double reconstruction_error{0.2};
};

struct AdaptivePolicyInput {
    double query_frequency{0.0};
    double update_frequency{0.0};
    double current_mae{0.0};
    std::vector<core::TimePoint> recent_points;
};

struct AdaptivePolicyDecision {
    CompressionPolicyScore score;
    bool use_hot_learned{false};
};

class AdaptiveCompressionPolicy {
public:
    explicit AdaptiveCompressionPolicy(
        AdaptivePolicyWeights weights = {},
        double threshold = 0.5);

    AdaptivePolicyDecision decide(const AdaptivePolicyInput& input) const;
    double volatility(const std::vector<core::TimePoint>& points) const noexcept;
    const AdaptivePolicyWeights& weights() const noexcept;
    double threshold() const noexcept;

private:
    static double saturating_score(double value, double scale) noexcept;

    AdaptivePolicyWeights weights_;
    double threshold_{0.5};
};

class AdaptiveWeightUpdater {
public:
    explicit AdaptiveWeightUpdater(
        AdaptivePolicyWeights initial = {},
        double alpha = 0.2);

    const AdaptivePolicyWeights& observe(
        double hot_mae,
        double pla_mae,
        double hot_logical_ratio,
        double pla_logical_ratio);

    const AdaptivePolicyWeights& weights() const noexcept;
    double ewma_gain() const noexcept;

private:
    void normalize() noexcept;

    AdaptivePolicyWeights weights_;
    double alpha_{0.2};
    double ewma_gain_{0.0};
};

} // namespace tsqc::compression
