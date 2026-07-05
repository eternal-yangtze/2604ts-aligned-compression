#include "tsqc/matching/WholeSequenceMatcher.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace tsqc::matching {

MatchResult WholeSequenceMatcher::top1(
    const std::vector<core::Segment>& query_segments,
    const std::vector<SequenceCandidate>& candidates) const {
    MatchResult best;
    best.distance = std::numeric_limits<double>::infinity();
    for (const auto& candidate : candidates) {
        const double distance = segment_mse_distance(query_segments, candidate.segments);
        if (distance < best.distance) {
            best.distance = distance;
            best.rank = 1;
            best.dataset_name = candidate.dataset_name;
            best.series_id = candidate.series_id;
        }
    }
    if (!std::isfinite(best.distance)) {
        best.distance = 0.0;
        best.rank = 0;
    }
    return best;
}

double WholeSequenceMatcher::segment_mse_distance(
    const std::vector<core::Segment>& lhs,
    const std::vector<core::Segment>& rhs) const {
    if (lhs.empty() || rhs.empty()) {
        return lhs.empty() && rhs.empty() ? 0.0 : std::numeric_limits<double>::infinity();
    }

    const double start = std::max(lhs.front().start_t, rhs.front().start_t);
    const double end = std::min(lhs.back().end_t, rhs.back().end_t);
    if (end < start) {
        return std::numeric_limits<double>::infinity();
    }

    std::size_t count = std::min<std::size_t>(64, std::max(lhs.size(), rhs.size()) * 2);
    count = std::max<std::size_t>(count, 1);
    double sum_squared = 0.0;
    std::size_t used = 0;
    for (std::size_t i = 0; i < count; ++i) {
        const double ratio = count == 1 ? 0.0 : static_cast<double>(i) / static_cast<double>(count - 1);
        const double t = start + ratio * (end - start);
        const auto lhs_it = std::find_if(lhs.begin(), lhs.end(), [&](const auto& segment) {
            return segment.contains(t);
        });
        const auto rhs_it = std::find_if(rhs.begin(), rhs.end(), [&](const auto& segment) {
            return segment.contains(t);
        });
        if (lhs_it == lhs.end() || rhs_it == rhs.end()) {
            continue;
        }
        const double diff = lhs_it->eval(t) - rhs_it->eval(t);
        sum_squared += diff * diff;
        ++used;
    }

    if (used == 0) {
        return std::numeric_limits<double>::infinity();
    }
    const double count_penalty =
        std::abs(static_cast<double>(lhs.size()) - static_cast<double>(rhs.size())) /
        static_cast<double>(std::max(lhs.size(), rhs.size()));
    return sum_squared / static_cast<double>(used) + count_penalty;
}

} // namespace tsqc::matching
