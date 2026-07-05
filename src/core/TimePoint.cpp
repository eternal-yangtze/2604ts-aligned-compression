#include "tsqc/core/TimePoint.hpp"

namespace tsqc::core {

TimePoint::TimePoint(double timestamp, double observed_value)
    : t(timestamp), value(observed_value) {}

} // namespace tsqc::core
