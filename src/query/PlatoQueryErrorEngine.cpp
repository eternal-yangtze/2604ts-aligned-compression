#include "tsqc/query/PlatoQueryErrorEngine.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

#include "tsqc/matching/WholeSequenceMatcher.hpp"

namespace tsqc::query {

PlatoQueryErrorEngine::PlatoQueryErrorEngine(std::vector<core::Segment> segments)
    : segments_(std::move(segments)) {}

PlatoQueryResult PlatoQueryErrorEngine::point_query(double t) const {
    PlatoQueryResult result;
    const auto* segment = locate(t);
    if (segment == nullptr) {
        return result;
    }
    result.query_value = segment->eval(t);
    result.compression_error_bound = segment->epsilon_inf;
    result.alignment_error_bound = segment->alignment_error_max;
    result.cold_error_bound = segment->cold_merge_error_l2;
    result.plato_residual_bound = std::min(segment->epsilon_inf, segment->residual_l2);
    result.orthogonality_ratio = segment->orthogonality_ratio;
    result.epsilon_cancellation_ratio = segment->epsilon_cancellation_ratio;
    result.estimated_point_count = 1;
    finalize(result);
    return result;
}

PlatoQueryResult PlatoQueryErrorEngine::range_sum(double l, double r) const {
    if (r < l) {
        std::swap(l, r);
    }
    PlatoQueryResult result;
    double weighted_orthogonality = 0.0;
    double weighted_cancellation = 0.0;
    for (const auto& segment : segments_) {
        if (!segment.overlaps(l, r)) {
            continue;
        }
        const std::size_t count = covered_count(segment, l, r);
        if (count == 0) {
            continue;
        }
        const bool full = l <= segment.start_t && segment.end_t <= r;
        result.query_value += model_sum(segment, l, r, count);
        if (full) {
            result.query_value += segment.residual_sum;
        } else {
            result.plato_residual_bound += std::sqrt(static_cast<double>(count)) * segment.residual_l2;
        }
        result.compression_error_bound += static_cast<double>(count) * segment.epsilon_inf;
        const double coverage = static_cast<double>(count) /
                                static_cast<double>(std::max<std::size_t>(segment.point_count, 1));
        result.alignment_error_bound += segment.alignment_error_sum * coverage;
        result.cold_error_bound += std::sqrt(static_cast<double>(count)) * segment.cold_merge_error_l2;
        weighted_orthogonality += segment.orthogonality_ratio * static_cast<double>(count);
        weighted_cancellation += segment.epsilon_cancellation_ratio * static_cast<double>(count);
        result.estimated_point_count += count;
    }
    if (result.estimated_point_count != 0) {
        const double count = static_cast<double>(result.estimated_point_count);
        result.orthogonality_ratio = weighted_orthogonality / count;
        result.epsilon_cancellation_ratio = weighted_cancellation / count;
    }
    finalize(result);
    return result;
}

PlatoQueryResult PlatoQueryErrorEngine::range_avg(double l, double r) const {
    auto result = range_sum(l, r);
    if (result.estimated_point_count == 0) {
        return result;
    }
    const double count = static_cast<double>(result.estimated_point_count);
    result.query_value /= count;
    result.compression_error_bound /= count;
    result.alignment_error_bound /= count;
    result.cold_error_bound /= count;
    result.plato_residual_bound /= count;
    finalize(result);
    return result;
}

PlatoMatchingResult PlatoQueryErrorEngine::whole_sequence_matching(
    const std::vector<core::Segment>& other) const {
    matching::WholeSequenceMatcher matcher;
    PlatoMatchingResult result;
    result.distance = matcher.segment_mse_distance(segments_, other);
    double residual_energy = 0.0;
    double orthogonality_sum = 0.0;
    std::size_t segment_count = 0;
    for (const auto& segment : segments_) {
        residual_energy += segment.residual_energy;
        orthogonality_sum += segment.orthogonality_ratio;
        ++segment_count;
    }
    for (const auto& segment : other) {
        residual_energy += segment.residual_energy;
        orthogonality_sum += segment.orthogonality_ratio;
        ++segment_count;
    }
    result.distance_bound = std::sqrt(std::max(0.0, residual_energy));
    result.orthogonality_ratio = segment_count == 0
                                     ? 0.0
                                     : orthogonality_sum / static_cast<double>(segment_count);
    return result;
}

const std::vector<core::Segment>& PlatoQueryErrorEngine::segments() const noexcept {
    return segments_;
}

const core::Segment* PlatoQueryErrorEngine::locate(double t) const {
    const auto it = std::find_if(segments_.begin(), segments_.end(), [t](const auto& segment) {
        return segment.contains(t);
    });
    return it == segments_.end() ? nullptr : &*it;
}

std::size_t PlatoQueryErrorEngine::covered_count(const core::Segment& segment, double l, double r) {
    if (segment.point_count == 0 || r < segment.start_t || segment.end_t < l) {
        return 0;
    }
    if (segment.end_t <= segment.start_t) {
        return l <= segment.start_t && segment.start_t <= r ? 1U : 0U;
    }
    const double overlap_l = std::max(l, segment.start_t);
    const double overlap_r = std::min(r, segment.end_t);
    const double ratio = std::max(0.0, overlap_r - overlap_l) / (segment.end_t - segment.start_t);
    const auto estimated = static_cast<std::size_t>(std::llround(
        ratio * static_cast<double>(segment.point_count > 1 ? segment.point_count - 1 : 1))) + 1U;
    return std::min(segment.point_count, estimated);
}

double PlatoQueryErrorEngine::model_sum(
    const core::Segment& segment,
    double l,
    double r,
    std::size_t count) {
    if (count == 0) {
        return 0.0;
    }
    const double start = std::max(l, segment.start_t);
    const double end = std::min(r, segment.end_t);
    if (count == 1 || end <= start) {
        return segment.eval(start);
    }
    double sum = 0.0;
    for (std::size_t i = 0; i < count; ++i) {
        const double ratio = static_cast<double>(i) / static_cast<double>(count - 1);
        sum += segment.eval(start + ratio * (end - start));
    }
    return sum;
}

void PlatoQueryErrorEngine::finalize(PlatoQueryResult& result) {
    result.total_error_bound = result.compression_error_bound + result.alignment_error_bound +
                               result.cold_error_bound + result.plato_residual_bound;
}

} // namespace tsqc::query
