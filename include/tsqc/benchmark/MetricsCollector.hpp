#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "tsqc/core/Metrics.hpp"
#include "tsqc/core/Segment.hpp"
#include "tsqc/core/TimeSeries.hpp"
#include "tsqc/alignment/TimestampAlignment.hpp"

namespace tsqc::benchmark {

/* 指标采集器。将压缩结构、查询误差、查询耗时和多来源误差上界汇总为 Metrics。 */
class MetricsCollector {
public:
    MetricsCollector() = default;

    core::Metrics collect(
        const core::TimeSeries& series,
        double eps,
        const std::vector<core::Segment>& hot_segments,
        const std::vector<core::Segment>& effective_segments,
        double cold_eps,
        const alignment::AlignmentResult& alignment_result,
        alignment::AlignmentStrategy alignment_strategy,
        double matching_distance,
        std::size_t matching_rank,
        std::string query_type,
        const std::vector<double>& truth,
        const std::vector<double>& approximate,
        double raw_query_time_ms,
        double compressed_query_time_ms) const;
};

} // namespace tsqc::benchmark
