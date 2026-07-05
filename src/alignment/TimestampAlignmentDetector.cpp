#include "tsqc/alignment/TimestampAlignmentDetector.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace tsqc::alignment {

AlignmentReport TimestampAlignmentDetector::detect(const core::TimeSeries& series, double reference_step) const {
    AlignmentReport report;
    report.original_point_count = series.size();
    report.aligned_point_count = series.size();
    if (series.size() <= 1) {
        report.estimated_step = reference_step;
        return report;
    }

    const auto& points = series.points();
    double gap_sum = 0.0;
    double min_gap = std::numeric_limits<double>::infinity();
    std::size_t positive_gap_count = 0;
    report.is_monotonic = true;

    /* 先扫描相邻时间戳间隔，得到单调性、重复时间戳、最小正间隔和最大间隔。
       这些统计量决定序列是否可以直接进入压缩阶段，或需要先做重采样对齐。 */
    for (std::size_t i = 1; i < points.size(); ++i) {
        const double gap = points[i].t - points[i - 1].t;
        if (gap < 0.0) {
            report.is_monotonic = false;
        }
        if (gap == 0.0) {
            report.has_duplicate_timestamps = true;
        }
        if (gap > 0.0 && std::isfinite(gap)) {
            gap_sum += gap;
            min_gap = std::min(min_gap, gap);
            report.max_timestamp_gap = std::max(report.max_timestamp_gap, gap);
            ++positive_gap_count;
        }
    }

    report.avg_timestamp_gap = positive_gap_count == 0 ? 0.0 : gap_sum / static_cast<double>(positive_gap_count);
    report.estimated_step = reference_step > 0.0 ? reference_step : (std::isfinite(min_gap) ? min_gap : report.avg_timestamp_gap);
    const double tolerance = std::max(std::abs(report.estimated_step) * 1e-6, 1e-9);
    report.is_regular_interval = report.is_monotonic && !report.has_duplicate_timestamps && report.estimated_step > 0.0;

    /* 再用估计步长检查每个 gap 是否落在规则采样网格上。
       gap 对应多个步长时，标记为缺失网格点；非整数倍时，标记为非规则间隔。 */
    for (std::size_t i = 1; i < points.size(); ++i) {
        const double gap = points[i].t - points[i - 1].t;
        if (gap <= 0.0) {
            continue;
        }
        const double units = gap / report.estimated_step;
        if (std::abs(units - std::round(units)) > tolerance) {
            report.is_regular_interval = false;
        }
        if (units > 1.5) {
            report.has_missing_grid_points = true;
        }
    }

    report.mode = (report.is_monotonic && report.is_regular_interval && !report.has_missing_grid_points &&
                   !report.has_duplicate_timestamps)
                      ? TimestampAlignmentMode::Aligned
                      : TimestampAlignmentMode::Unaligned;
    return report;
}

} // namespace tsqc::alignment
