#pragma once

#include <vector>

#include "tsqc/alignment/TimestampAlignment.hpp"
#include "tsqc/core/TimePoint.hpp"
#include "tsqc/core/TimeSeries.hpp"

namespace tsqc::alignment {

/* 时间对齐策略参数。strategy 决定是否重采样以及如何估计新网格点的值。 */
struct AlignmentOptions {
    AlignmentStrategy strategy{AlignmentStrategy::None};
    AlignmentReference reference{AlignmentReference::PerSeries};
    TimestampDisorderPolicy disorder_policy{TimestampDisorderPolicy::Reject};
    double alignment_step{0.0};
    double max_alignment_gap{0.0};
    bool allow_duplicate_timestamps{false};
};

/* 根据检测结果和用户策略执行时间对齐。输出新的 TimeSeries 和对齐误差上界。 */
class TimestampAligner {
public:
    std::pair<core::TimeSeries, AlignmentResult> align(
        const core::TimeSeries& series,
        const AlignmentOptions& options) const;

private:
    static std::vector<core::TimePoint> normalize_points(
        const std::vector<core::TimePoint>& points,
        const AlignmentOptions& options,
        bool& monotonic);
    static double estimate_step(const std::vector<core::TimePoint>& points, double requested_step);
    static AlignedPointInfo align_at(
        const std::vector<core::TimePoint>& points,
        double t,
        AlignmentStrategy strategy,
        double max_alignment_gap);
};

} // namespace tsqc::alignment
