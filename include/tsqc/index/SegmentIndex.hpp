#pragma once

#include <vector>

#include "tsqc/core/Segment.hpp"
#include "tsqc/index/ISegmentIndex.hpp"

namespace tsqc::index {

/* 轻量段索引。当前实现保存排序后的 Segment 列表，并按时间范围定位覆盖查询的段。 */
class SegmentIndex : public ISegmentIndex {
public:
    SegmentIndex() = default;
    explicit SegmentIndex(std::vector<core::Segment> segments);

    void build(std::vector<core::Segment> segments);
    std::optional<std::size_t> locate_point(double t) const override;
    std::vector<std::size_t> locate_range(double l, double r) const override;
    const std::vector<core::Segment>& segments() const noexcept;

private:
    std::vector<core::Segment> segments_;
};

} // namespace tsqc::index
