#pragma once

#include <cstddef>
#include <vector>

#include "tsqc/compression/ErrorTracker.hpp"
#include "tsqc/compression/LeastSquaresFitter.hpp"
#include "tsqc/core/Segment.hpp"
#include "tsqc/core/TimePoint.hpp"

namespace tsqc::compression {

/* 冷层合并参数。cold_l2_limit 和 cold_gamma_limit 为可选约束，负数表示关闭。 */
struct CompressionConfig {
    double eps{0.01};
    bool enable_cold_merge{false};
    double cold_eps{0.02};
    double cold_l2_limit{-1.0};
    double cold_gamma_limit{-1.0};
    std::size_t cold_min_segments{2};
};

/* 冷层段合并器。它基于热段端点重构近似点，判断相邻段组合后是否仍满足冷层误差约束。 */
class ColdSegmentMerger {
public:
    ColdSegmentMerger() = default;

    std::vector<core::Segment> merge(const std::vector<core::Segment>& hot_segments, const CompressionConfig& config) const;

private:
    core::Segment merge_group(const std::vector<core::Segment>& group) const;
    bool can_merge(const std::vector<core::Segment>& group, const core::Segment& next, const CompressionConfig& config) const;
    static std::vector<core::TimePoint> reconstruct_endpoint_points(const std::vector<core::Segment>& group);

    LeastSquaresFitter fitter_;
    ErrorTracker error_tracker_;
};

} // namespace tsqc::compression
