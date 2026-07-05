#include "tsqc/query/CompressedQueryEngine.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace tsqc::query {

CompressedQueryEngine::CompressedQueryEngine(std::vector<core::Segment> segments)
    : segments_(std::move(segments)), index_(segments_) {}

double CompressedQueryEngine::point_query(double t) const {
    /* 点查询只需定位覆盖 t 的段，并在该段模型上求值。
       未命中时返回 0.0，保持与当前 IQueryEngine 接口的简化约定一致。 */
    const auto idx = index_.locate_point(t);
    if (!idx) {
        return 0.0;
    }
    return segments_[*idx].eval(t);
}

double CompressedQueryEngine::range_sum(double l, double r) const {
    if (r < l) {
        std::swap(l, r);
    }

    /* 范围查询先找出与 [l,r] 相交的段，再用段级 sum_y 按覆盖比例累计。
       当前实现不展开原始点，也不做连续函数积分。 */
    double sum = 0.0;
    for (const auto idx : index_.locate_range(l, r)) {
        const auto& segment = segments_[idx];
        const double segment_length = segment.end_t - segment.start_t;
        if (segment_length <= 0.0) {
            if (l <= segment.start_t && segment.start_t <= r) {
                sum += segment.sum_y;
            }
            continue;
        }

        const double overlap_l = std::max(l, segment.start_t);
        const double overlap_r = std::min(r, segment.end_t);
        const double overlap_length = std::max(0.0, overlap_r - overlap_l);
        const double covered_ratio = std::min(1.0, overlap_length / segment_length);
        /* 对规则和非规则时间戳都采用同一个工程近似：
           用区间重叠长度占段长度的比例，估计该段 sum_y 对查询范围的贡献。 */
        sum += segment.sum_y * covered_ratio;
    }
    return sum;
}

double CompressedQueryEngine::range_avg(double l, double r) const {
    if (r < l) {
        std::swap(l, r);
    }

    /* range_avg 与 range_sum 使用同一套段定位逻辑，同时估计被覆盖点数作为分母。 */
    double sum = 0.0;
    double estimated_count = 0.0;
    for (const auto idx : index_.locate_range(l, r)) {
        const auto& segment = segments_[idx];
        const double segment_length = segment.end_t - segment.start_t;
        double covered_ratio = 0.0;
        if (segment_length <= 0.0) {
            covered_ratio = (l <= segment.start_t && segment.start_t <= r) ? 1.0 : 0.0;
        } else {
            const double overlap_l = std::max(l, segment.start_t);
            const double overlap_r = std::min(r, segment.end_t);
            const double overlap_length = std::max(0.0, overlap_r - overlap_l);
            covered_ratio = std::min(1.0, overlap_length / segment_length);
        }
        sum += segment.sum_y * covered_ratio;
        estimated_count += static_cast<double>(segment.point_count) * covered_ratio;
    }
    return estimated_count <= 0.0 ? 0.0 : sum / estimated_count;
}

const std::vector<core::Segment>& CompressedQueryEngine::segments() const noexcept {
    return segments_;
}

} // namespace tsqc::query
