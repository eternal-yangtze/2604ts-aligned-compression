#pragma once

#include <cstddef>
#include <vector>

#include "tsqc/alignment/TimestampAlignment.hpp"

namespace tsqc::core {

enum class SegmentFunctionKind {
    Linear,
    Quadratic,
    Exponential,
    Radical
};

class Segment {
public:
    double start_t{0.0};
    double end_t{0.0};
    double a{0.0};
    double b{0.0};
    SegmentFunctionKind function_kind{SegmentFunctionKind::Linear};
    std::vector<double> function_params;
    std::size_t point_count{0};
    double epsilon_inf{0.0};
    double sum_y{0.0};
    double min_y{0.0};
    double max_y{0.0};
    double error_l2{0.0};
    double gamma_sum{0.0};
    double residual_sum{0.0};
    double residual_l2{0.0};
    double residual_energy{0.0};
    double residual_dot_f{0.0};
    double function_l2{0.0};
    double orthogonality_ratio{0.0};
    double epsilon_cancellation_ratio{0.0};
    double alignment_error_sum{0.0};
    double alignment_error_max{0.0};
    double alignment_error_l2{0.0};
    double compression_error_l2{0.0};
    double cold_merge_error_l2{0.0};
    double total_error_upper_bound{0.0};
    alignment::TimestampAlignmentMode alignment_mode{alignment::TimestampAlignmentMode::Aligned};

    Segment() = default;
    Segment(double start, double end, double slope, double intercept, std::size_t count);

    double eval(double t) const noexcept;
    bool contains(double t) const noexcept;
    bool overlaps(double l, double r) const noexcept;
};

} // namespace tsqc::core
