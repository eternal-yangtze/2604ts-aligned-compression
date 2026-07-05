#include "tsqc/alignment/MultiSourceAlignment.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <set>
#include <stdexcept>

namespace tsqc::alignment {

namespace {

std::string source_key(const io::MultiSourceSeries& source) {
    return source.source_id + "_" + source.sensor_type;
}

std::set<double> timestamp_set(const core::TimeSeries& series) {
    std::set<double> timestamps;
    for (const auto& point : series.points()) {
        timestamps.insert(point.t);
    }
    return timestamps;
}

AlignmentStrategy effective_strategy(AlignmentStrategy strategy) {
    return strategy == AlignmentStrategy::None ? AlignmentStrategy::LinearInterpolation : strategy;
}

} // namespace

AlignmentGrid parse_alignment_grid(const std::string& value) {
    if (value == "union") {
        return AlignmentGrid::Union;
    }
    if (value == "intersection") {
        return AlignmentGrid::Intersection;
    }
    throw std::runtime_error("Unknown alignment grid: " + value);
}

const char* to_string(AlignmentGrid grid) noexcept {
    switch (grid) {
    case AlignmentGrid::Union:
        return "union";
    case AlignmentGrid::Intersection:
        return "intersection";
    }
    return "unknown";
}

GroupAlignmentReport MultiSourceAlignmentDetector::detect(const io::MultiSourceGroup& group) const {
    GroupAlignmentReport report;
    report.alignment_group = group.alignment_group;
    report.source_count = group.sources.size();
    if (group.sources.empty()) {
        return report;
    }

    std::set<double> intersection = timestamp_set(group.sources.front().series);
    std::set<double> uni = intersection;
    report.is_group_aligned = true;

    for (const auto& source : group.sources) {
        const auto timestamps = timestamp_set(source.series);
        report.per_source_point_count[source_key(source)] = source.series.size();
        if (timestamps != timestamp_set(group.sources.front().series)) {
            report.is_group_aligned = false;
        }

        std::set<double> next_intersection;
        std::set_intersection(
            intersection.begin(),
            intersection.end(),
            timestamps.begin(),
            timestamps.end(),
            std::inserter(next_intersection, next_intersection.begin()));
        intersection = std::move(next_intersection);

        uni.insert(timestamps.begin(), timestamps.end());
    }

    report.common_timestamp_count = intersection.size();
    report.union_timestamp_count = uni.size();
    report.shared_grid_ratio =
        report.union_timestamp_count == 0
            ? 1.0
            : static_cast<double>(report.common_timestamp_count) / static_cast<double>(report.union_timestamp_count);
    std::size_t missing = 0;
    for (const auto& source : group.sources) {
        const auto timestamps = timestamp_set(source.series);
        missing += uni.size() > timestamps.size() ? uni.size() - timestamps.size() : 0;
    }
    report.missing_timestamp_count = missing;
    return report;
}

MultiSourceAlignmentOutput MultiSourceAligner::align(
    const io::MultiSourceGroup& group,
    AlignmentStrategy strategy,
    AlignmentGrid grid,
    double max_alignment_gap) const {
    MultiSourceAlignmentOutput output;
    MultiSourceAlignmentDetector detector;
    output.before = detector.detect(group);

    const auto target_grid = build_grid(group, grid);
    output.sources.reserve(group.sources.size());
    const auto interpolation_strategy = effective_strategy(strategy);

    for (const auto& source : group.sources) {
        MultiSourceAlignedSeries aligned;
        aligned.source = source;
        aligned.source.series = core::TimeSeries(source.scenario_id, source.series.series_id());
        aligned.alignment_result.report.original_point_count = source.series.size();
        aligned.alignment_result.report.aligned_point_count = target_grid.size();
        aligned.alignment_result.report.mode = output.before.is_group_aligned
                                                   ? TimestampAlignmentMode::Aligned
                                                   : TimestampAlignmentMode::Unaligned;

        for (const double t : target_grid) {
            const auto [point, bound] =
                interpolate_at(source.series.points(), t, interpolation_strategy, max_alignment_gap);
            aligned.source.series.add_point(point);
            aligned.alignment_result.alignment_error_sum += bound;
            aligned.alignment_result.alignment_error_max = std::max(aligned.alignment_result.alignment_error_max, bound);
            aligned.alignment_result.alignment_error_l2 += bound * bound;
        }
        aligned.alignment_result.alignment_error_l2 = std::sqrt(aligned.alignment_result.alignment_error_l2);
        output.sources.push_back(std::move(aligned));
    }

    io::MultiSourceGroup aligned_group;
    aligned_group.alignment_group = group.alignment_group;
    for (const auto& source : output.sources) {
        aligned_group.sources.push_back(source.source);
    }
    output.after = detector.detect(aligned_group);
    return output;
}

std::vector<double> MultiSourceAligner::build_grid(const io::MultiSourceGroup& group, AlignmentGrid grid) {
    if (group.sources.empty()) {
        return {};
    }

    std::set<double> result = timestamp_set(group.sources.front().series);
    if (grid == AlignmentGrid::Union) {
        for (std::size_t i = 1; i < group.sources.size(); ++i) {
            const auto timestamps = timestamp_set(group.sources[i].series);
            result.insert(timestamps.begin(), timestamps.end());
        }
    } else {
        for (std::size_t i = 1; i < group.sources.size(); ++i) {
            const auto timestamps = timestamp_set(group.sources[i].series);
            std::set<double> next;
            std::set_intersection(
                result.begin(),
                result.end(),
                timestamps.begin(),
                timestamps.end(),
                std::inserter(next, next.begin()));
            result = std::move(next);
        }
    }
    return {result.begin(), result.end()};
}

std::pair<core::TimePoint, double> MultiSourceAligner::interpolate_at(
    const std::vector<core::TimePoint>& points,
    double t,
    AlignmentStrategy strategy,
    double max_alignment_gap) {
    if (points.empty()) {
        return {{t, 0.0}, 0.0};
    }

    const auto upper = std::lower_bound(points.begin(), points.end(), t, [](const auto& point, double value) {
        return point.t < value;
    });

    if (upper == points.begin()) {
        return {{t, upper->value}, 0.0};
    }
    if (upper == points.end()) {
        return {{t, points.back().value}, 0.0};
    }
    if (upper->t == t) {
        return {{t, upper->value}, 0.0};
    }

    const auto& right = *upper;
    const auto& left = *(upper - 1);
    const double gap = right.t - left.t;
    if (gap <= 0.0) {
        return {{t, left.value}, std::abs(right.value - left.value)};
    }
    if (max_alignment_gap > 0.0 && gap > max_alignment_gap) {
        const double value = std::abs(t - left.t) <= std::abs(right.t - t) ? left.value : right.value;
        return {{t, value}, std::abs(right.value - left.value)};
    }

    double value = 0.0;
    if (strategy == AlignmentStrategy::Nearest) {
        value = std::abs(t - left.t) <= std::abs(right.t - t) ? left.value : right.value;
    } else {
        const double ratio = (t - left.t) / gap;
        value = left.value + ratio * (right.value - left.value);
    }

    double bound = 0.0;
    if (strategy == AlignmentStrategy::PlatoStyleBounded) {
        const double local_slope_bound = std::abs(right.value - left.value) / gap;
        const double time_offset_bound = std::min(std::abs(t - left.t), std::abs(right.t - t));
        bound = std::max(std::abs(value - left.value), std::abs(value - right.value));
        bound = std::max(bound, local_slope_bound * time_offset_bound);
    }
    return {{t, value}, bound};
}

} // namespace tsqc::alignment
