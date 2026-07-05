#pragma once

#include "tsqc/alignment/TimestampAlignment.hpp"
#include "tsqc/core/TimeSeries.hpp"

namespace tsqc::alignment {

/* 检测时间戳是否单调、是否规则采样、是否存在重复时间戳或缺失网格点。
   该类只输出诊断报告，不修改原始序列。 */
class TimestampAlignmentDetector {
public:
    AlignmentReport detect(const core::TimeSeries& series, double reference_step = 0.0) const;
};

} // namespace tsqc::alignment
