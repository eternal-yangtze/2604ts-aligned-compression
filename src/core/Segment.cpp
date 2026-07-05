#include "tsqc/core/Segment.hpp"

#include <algorithm>
#include <cmath>

namespace tsqc::core {

Segment::Segment(double start, double end, double slope, double intercept, std::size_t count)
    : start_t(start), end_t(end), a(slope), b(intercept), function_params{slope, intercept}, point_count(count) {}

double Segment::eval(double t) const noexcept {
    if (function_params.empty()) {
        return a * t + b;
    }
    switch (function_kind) {
    case SegmentFunctionKind::Linear:
        return function_params[0] * t + function_params[1];
    case SegmentFunctionKind::Quadratic:
        return function_params[0] * t * t + function_params[1] * t + function_params[2];
    case SegmentFunctionKind::Exponential:
        return function_params[0] * std::exp(function_params[1] * t);
    case SegmentFunctionKind::Radical:
        return function_params[0] * std::sqrt(std::max(0.0, t + function_params[2])) + function_params[1];
    }
    return a * t + b;
}

bool Segment::contains(double t) const noexcept {
    return start_t <= t && t <= end_t;
}

bool Segment::overlaps(double l, double r) const noexcept {
    if (r < l) {
        std::swap(l, r);
    }
    return !(end_t < l || r < start_t);
}

} // namespace tsqc::core
