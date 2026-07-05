#pragma once

namespace tsqc::core {

class QueryRange {
public:
    double l{0.0};
    double r{0.0};

    QueryRange() = default;
    QueryRange(double left, double right);

    bool valid() const noexcept;
};

} // namespace tsqc::core
