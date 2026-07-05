#include "tsqc/compression/ErrorTracker.hpp"

#include <cmath>
#include <limits>

namespace tsqc::compression {

double ErrorTracker::max_abs_error(const std::vector<core::TimePoint>& points, double a, double b) const {
    if (points.empty()) {
        return 0.0;
    }
    if (!std::isfinite(a) || !std::isfinite(b)) {
        return std::numeric_limits<double>::infinity();
    }

    double max_error = 0.0;
    for (const auto& p : points) {
        if (!std::isfinite(p.t) || !std::isfinite(p.value)) {
            return std::numeric_limits<double>::infinity();
        }
        const double estimate = a * p.t + b;
        if (!std::isfinite(estimate)) {
            return std::numeric_limits<double>::infinity();
        }
        const double error = std::abs(p.value - estimate);
        if (error > max_error) {
            max_error = error;
        }
    }
    return max_error;
}

double ErrorTracker::l2_error(const std::vector<core::TimePoint>& points, double a, double b) const {
    if (points.empty()) {
        return 0.0;
    }
    if (!std::isfinite(a) || !std::isfinite(b)) {
        return std::numeric_limits<double>::infinity();
    }

    double sum = 0.0;
    for (const auto& p : points) {
        if (!std::isfinite(p.t) || !std::isfinite(p.value)) {
            return std::numeric_limits<double>::infinity();
        }
        const double estimate = a * p.t + b;
        if (!std::isfinite(estimate)) {
            return std::numeric_limits<double>::infinity();
        }
        const double error = p.value - estimate;
        sum += error * error;
        if (!std::isfinite(sum)) {
            return std::numeric_limits<double>::infinity();
        }
    }
    return std::sqrt(sum);
}

double ErrorTracker::gamma_sum(const std::vector<core::TimePoint>& points, double a, double b) const {
    if (points.empty()) {
        return 0.0;
    }
    if (!std::isfinite(a) || !std::isfinite(b)) {
        return std::numeric_limits<double>::infinity();
    }

    double gamma = 0.0;
    for (const auto& p : points) {
        if (!std::isfinite(p.t) || !std::isfinite(p.value)) {
            return std::numeric_limits<double>::infinity();
        }
        gamma += p.value - (a * p.t + b);
        if (!std::isfinite(gamma)) {
            return std::numeric_limits<double>::infinity();
        }
    }
    return std::abs(gamma);
}

} // namespace tsqc::compression
