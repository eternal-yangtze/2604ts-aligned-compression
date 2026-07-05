#pragma once

#include <utility>
#include <vector>

#include "tsqc/core/TimePoint.hpp"

namespace tsqc::compression {

class LeastSquaresFitter {
public:
    LeastSquaresFitter() = default;

    std::pair<double, double> fit(const std::vector<core::TimePoint>& points) const;
};

} // namespace tsqc::compression
