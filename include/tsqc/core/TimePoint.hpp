#pragma once

namespace tsqc::core {

struct TimePoint {
    double t{0.0};
    double value{0.0};

    TimePoint() = default;
    TimePoint(double timestamp, double observed_value);
};

} // namespace tsqc::core
