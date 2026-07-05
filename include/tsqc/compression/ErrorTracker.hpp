#pragma once

#include <vector>

#include "tsqc/core/TimePoint.hpp"

namespace tsqc::compression {

class ErrorTracker {
public:
    ErrorTracker() = default;

    double max_abs_error(const std::vector<core::TimePoint>& points, double a, double b) const;
    double l2_error(const std::vector<core::TimePoint>& points, double a, double b) const;
    double gamma_sum(const std::vector<core::TimePoint>& points, double a, double b) const;
};

} // namespace tsqc::compression
