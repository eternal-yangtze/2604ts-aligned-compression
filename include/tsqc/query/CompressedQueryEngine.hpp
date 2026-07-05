#pragma once

#include <vector>

#include "tsqc/core/Segment.hpp"
#include "tsqc/index/SegmentIndex.hpp"
#include "tsqc/query/IQueryEngine.hpp"

namespace tsqc::query {

/* 压缩态查询引擎。查询只访问 SegmentIndex 和 Segment 摘要，不恢复原始时间点。 */
class CompressedQueryEngine : public IQueryEngine {
public:
    CompressedQueryEngine() = default;
    explicit CompressedQueryEngine(std::vector<core::Segment> segments);

    double point_query(double t) const override;

    /* 使用段级摘要估计范围和。部分段覆盖按区间重叠比例近似，不展开原始点。 */
    double range_sum(double l, double r) const override;

    double range_avg(double l, double r) const override;
    const std::vector<core::Segment>& segments() const noexcept;

private:
    std::vector<core::Segment> segments_;
    index::SegmentIndex index_;
};

} // namespace tsqc::query
