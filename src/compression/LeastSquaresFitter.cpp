#include "tsqc/compression/LeastSquaresFitter.hpp"

#include <cmath>
#include <limits>

namespace tsqc::compression {

std::pair<double, double> LeastSquaresFitter::fit(const std::vector<core::TimePoint>& points) const {
    if (points.empty()) {
        return {0.0, 0.0};
    }
    if (points.size() == 1) {
        return {0.0, std::isfinite(points.front().value) ? points.front().value : 0.0};
    }

    double sum_t = 0.0;
    double sum_y = 0.0;
    double sum_tt = 0.0;
    double sum_ty = 0.0;
    std::size_t finite_count = 0;
    for (const auto& p : points) {
        if (!std::isfinite(p.t) || !std::isfinite(p.value)) {
            continue;
        }
        sum_t += p.t;
        sum_y += p.value;
        sum_tt += p.t * p.t;
        sum_ty += p.t * p.value;
        ++finite_count;
    }

    if (finite_count == 0) {
        return {0.0, 0.0};
    }
    if (finite_count == 1) {
        return {0.0, sum_y};
    }

    const double n = static_cast<double>(finite_count);
    const double denom = n * sum_tt - sum_t * sum_t;
    const double scale = std::max(1.0, std::abs(n * sum_tt) + std::abs(sum_t * sum_t));
    if (!std::isfinite(denom) || std::abs(denom) <= std::numeric_limits<double>::epsilon() * scale * 16.0) {
        return {0.0, sum_y / n};
    }

    const double a = (n * sum_ty - sum_t * sum_y) / denom;
    const double b = (sum_y - a * sum_t) / n;
    if (!std::isfinite(a) || !std::isfinite(b)) {
        return {0.0, sum_y / n};
    }
    return {a, b};
}

} // namespace tsqc::compression
