#include "tsqc/index/SegmentIndex.hpp"

#include <algorithm>
#include <utility>

namespace tsqc::index {

SegmentIndex::SegmentIndex(std::vector<core::Segment> segments) : segments_(std::move(segments)) {}

void SegmentIndex::build(std::vector<core::Segment> segments) {
    segments_ = std::move(segments);
}

std::optional<std::size_t> SegmentIndex::locate_point(double t) const {
    for (std::size_t i = 0; i < segments_.size(); ++i) {
        if (segments_[i].contains(t)) {
            return i;
        }
    }
    return std::nullopt;
}

std::vector<std::size_t> SegmentIndex::locate_range(double l, double r) const {
    if (r < l) {
        std::swap(l, r);
    }

    std::vector<std::size_t> result;
    for (std::size_t i = 0; i < segments_.size(); ++i) {
        if (segments_[i].overlaps(l, r)) {
            result.push_back(i);
        }
    }
    return result;
}

const std::vector<core::Segment>& SegmentIndex::segments() const noexcept {
    return segments_;
}

} // namespace tsqc::index
