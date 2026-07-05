#pragma once

#include <cstddef>
#include <string>

namespace tsqc::alignment {

enum class TimestampAlignmentMode {
    Aligned,
    Unaligned,
    Mixed
};

enum class AlignmentStrategy {
    None,
    Nearest,
    LinearInterpolation,
    PlatoStyleBounded
};

enum class AlignmentReference {
    Auto,
    Global,
    PerSeries
};

enum class TimestampDisorderPolicy {
    Reject,
    Sort,
    Skip
};

struct AlignmentReport {
    TimestampAlignmentMode mode{TimestampAlignmentMode::Aligned};
    bool is_monotonic{true};
    bool is_regular_interval{true};
    bool has_duplicate_timestamps{false};
    bool has_missing_grid_points{false};
    double estimated_step{0.0};
    double max_timestamp_gap{0.0};
    double avg_timestamp_gap{0.0};
    std::size_t original_point_count{0};
    std::size_t aligned_point_count{0};
};

struct AlignedPointInfo {
    double aligned_t{0.0};
    double aligned_value{0.0};
    double source_left_t{0.0};
    double source_right_t{0.0};
    double source_left_value{0.0};
    double source_right_value{0.0};
    double local_slope_bound{0.0};
    double time_offset_bound{0.0};
    double alignment_error_bound{0.0};
};

struct AlignmentResult {
    AlignmentReport report;
    double alignment_error_sum{0.0};
    double alignment_error_max{0.0};
    double alignment_error_l2{0.0};
};

struct ErrorBoundBreakdown {
    double compression_error_bound{0.0};
    double alignment_error_bound{0.0};
    double cold_merge_error_bound{0.0};
    double total_error_bound{0.0};
};

const char* to_string(TimestampAlignmentMode mode) noexcept;
const char* to_string(AlignmentStrategy strategy) noexcept;
AlignmentStrategy parse_alignment_strategy(const std::string& value);
AlignmentReference parse_alignment_reference(const std::string& value);
TimestampDisorderPolicy parse_timestamp_disorder_policy(const std::string& value);

} // namespace tsqc::alignment
