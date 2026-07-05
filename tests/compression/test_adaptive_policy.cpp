#include "catch2_compat.hpp"

#include <cmath>

#include "tsqc/compression/AdaptiveCompressionPolicy.hpp"

TEST_CASE("adaptive policy keeps low activity stable series cold") {
    tsqc::compression::AdaptiveCompressionPolicy policy;
    tsqc::compression::AdaptivePolicyInput input;
    input.query_frequency = 1.0;
    input.update_frequency = 1.0;
    input.current_mae = 0.001;
    input.recent_points = {{0.0, 1.0}, {1.0, 1.0}, {2.0, 1.0}};

    const auto decision = policy.decide(input);
    REQUIRE(!decision.use_hot_learned);
    REQUIRE(decision.score.final_score < policy.threshold());
}

TEST_CASE("adaptive policy sends active volatile inaccurate series hot") {
    tsqc::compression::AdaptiveCompressionPolicy policy;
    tsqc::compression::AdaptivePolicyInput input;
    input.query_frequency = 100.0;
    input.update_frequency = 100.0;
    input.current_mae = 1.0;
    input.recent_points = {{0.0, 0.0}, {1.0, 10.0}, {2.0, -10.0}, {3.0, 15.0}};

    const auto decision = policy.decide(input);
    REQUIRE(decision.use_hot_learned);
    REQUIRE(decision.score.final_score > policy.threshold());
}

TEST_CASE("adaptive policy volatility is mean absolute first difference") {
    tsqc::compression::AdaptiveCompressionPolicy policy;
    const std::vector<tsqc::core::TimePoint> points{{0.0, 1.0}, {1.0, 4.0}, {2.0, 2.0}};
    REQUIRE(std::abs(policy.volatility(points) - 2.5) <= 1e-12);
}

TEST_CASE("adaptive weight updater reinforces sustained hot gain") {
    tsqc::compression::AdaptiveWeightUpdater updater({}, 0.5);
    const auto before = updater.weights();
    const double before_focus = before.query_frequency + before.reconstruction_error;
    updater.observe(0.05, 0.10, 0.30, 0.40);
    const auto after = updater.observe(0.04, 0.10, 0.25, 0.40);
    const double after_focus = after.query_frequency + after.reconstruction_error;

    REQUIRE(updater.ewma_gain() > 0.0);
    REQUIRE(after_focus > before_focus);
}
