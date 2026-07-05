#pragma once

#include <vector>

#include "tsqc/core/Segment.hpp"

namespace tsqc::query {

struct PlatoQueryResult {
    double query_value{0.0};
    double compression_error_bound{0.0};
    double alignment_error_bound{0.0};
    double cold_error_bound{0.0};
    double plato_residual_bound{0.0};
    double total_error_bound{0.0};
    double orthogonality_ratio{0.0};
    double epsilon_cancellation_ratio{0.0};
    std::size_t estimated_point_count{0};
};

struct PlatoMatchingResult {
    double distance{0.0};
    double distance_bound{0.0};
    double orthogonality_ratio{0.0};
};

class PlatoQueryErrorEngine {
public:
    PlatoQueryErrorEngine() = default;
    explicit PlatoQueryErrorEngine(std::vector<core::Segment> segments);

    PlatoQueryResult point_query(double t) const;
    PlatoQueryResult range_sum(double l, double r) const;
    PlatoQueryResult range_avg(double l, double r) const;
    PlatoMatchingResult whole_sequence_matching(const std::vector<core::Segment>& other) const;

    const std::vector<core::Segment>& segments() const noexcept;

private:
    const core::Segment* locate(double t) const;
    static std::size_t covered_count(const core::Segment& segment, double l, double r);
    static double model_sum(const core::Segment& segment, double l, double r, std::size_t count);
    static void finalize(PlatoQueryResult& result);

    std::vector<core::Segment> segments_;
};

} // namespace tsqc::query
