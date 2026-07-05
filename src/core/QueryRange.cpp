#include "tsqc/core/QueryRange.hpp"

namespace tsqc::core {

QueryRange::QueryRange(double left, double right) : l(left), r(right) {}

bool QueryRange::valid() const noexcept {
    return l <= r;
}

} // namespace tsqc::core
