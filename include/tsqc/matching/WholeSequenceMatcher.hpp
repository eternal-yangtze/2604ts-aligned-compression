#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "tsqc/core/Segment.hpp"

namespace tsqc::matching {

struct SequenceCandidate {
    std::string dataset_name;
    std::string series_id;
    std::vector<core::Segment> segments;
};

struct MatchResult {
    double distance{0.0};
    std::size_t rank{0};
    std::string dataset_name;
    std::string series_id;
};

class WholeSequenceMatcher {
public:
    MatchResult top1(
        const std::vector<core::Segment>& query_segments,
        const std::vector<SequenceCandidate>& candidates) const;

    double segment_mse_distance(
        const std::vector<core::Segment>& lhs,
        const std::vector<core::Segment>& rhs) const;
};

} // namespace tsqc::matching
