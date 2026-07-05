#include "tsqc/query/TruthQueryEngine.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace tsqc::query {

TruthQueryEngine::TruthQueryEngine(core::TimeSeries series) : series_(std::move(series)) {}

double TruthQueryEngine::point_query(double t) const {
    const auto& points = series_.points();
    if (points.empty()) {
        return 0.0;
    }

    const auto it = std::lower_bound(points.begin(), points.end(), t, [](const core::TimePoint& point, double value) {
        return point.t < value;
    });
    if (it == points.begin()) {
        return it->value;
    }
    if (it == points.end()) {
        return points.back().value;
    }

    const auto prev = std::prev(it);
    return (std::abs(prev->t - t) <= std::abs(it->t - t)) ? prev->value : it->value;
}

double TruthQueryEngine::range_sum(double l, double r) const {
    if (r < l) {
        std::swap(l, r);
    }

    double sum = 0.0;
    for (const auto& point : series_.points()) {
        if (l <= point.t && point.t <= r) {
            sum += point.value;
        }
    }
    return sum;
}

double TruthQueryEngine::range_avg(double l, double r) const {
    if (r < l) {
        std::swap(l, r);
    }

    double sum = 0.0;
    std::size_t count = 0;
    for (const auto& point : series_.points()) {
        if (l <= point.t && point.t <= r) {
            sum += point.value;
            ++count;
        }
    }
    return count == 0 ? 0.0 : sum / static_cast<double>(count);
}

const core::TimeSeries& TruthQueryEngine::series() const noexcept {
    return series_;
}

} // namespace tsqc::query
