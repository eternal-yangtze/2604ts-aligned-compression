#pragma once

#include "tsqc/core/TimeSeries.hpp"
#include "tsqc/query/IQueryEngine.hpp"

namespace tsqc::query {

/* Raw Scan 查询基线。直接在原始 TimeSeries 上计算结果，用于评估压缩态查询的误差和耗时。 */
class TruthQueryEngine : public IQueryEngine {
public:
    TruthQueryEngine() = default;
    explicit TruthQueryEngine(core::TimeSeries series);

    double point_query(double t) const override;
    double range_sum(double l, double r) const override;
    double range_avg(double l, double r) const override;
    const core::TimeSeries& series() const noexcept;

private:
    core::TimeSeries series_;
};

} // namespace tsqc::query
