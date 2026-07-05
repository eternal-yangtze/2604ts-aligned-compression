#pragma once

namespace tsqc::query {

class IQueryEngine {
public:
    virtual ~IQueryEngine() = default;

    virtual double point_query(double t) const = 0;

    // First-stage design note:
    // range_sum intentionally does not assume a continuous-time integral model.
    // Regular and irregular timestamps use the same segment-level approximation path.
    // Tighter Plato-style deterministic error bounds are reserved for later stages.
    virtual double range_sum(double l, double r) const = 0;

    virtual double range_avg(double l, double r) const = 0;
};

} // namespace tsqc::query
