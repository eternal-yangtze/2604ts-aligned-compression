#pragma once

#include <cstddef>
#include <optional>
#include <vector>

namespace tsqc::index {

class ISegmentIndex {
public:
    virtual ~ISegmentIndex() = default;

    virtual std::optional<std::size_t> locate_point(double t) const = 0;
    virtual std::vector<std::size_t> locate_range(double l, double r) const = 0;
};

} // namespace tsqc::index
