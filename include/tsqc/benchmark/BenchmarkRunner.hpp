#pragma once

#include <vector>

#include "tsqc/config/ExperimentConfig.hpp"
#include "tsqc/core/Metrics.hpp"

namespace tsqc::benchmark {

/* 端到端实验调度器。负责串联加载、对齐、压缩、可选冷合并、Raw/Compressed 查询和指标采集。 */
class BenchmarkRunner {
public:
    BenchmarkRunner() = default;

    std::vector<core::Metrics> run(const config::ExperimentConfig& config) const;
    std::size_t loaded_series_count() const noexcept;
    std::size_t processed_series_count() const noexcept;

private:
    mutable std::size_t loaded_series_count_{0};
    mutable std::size_t processed_series_count_{0};
};

} // namespace tsqc::benchmark
