#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "tsqc/core/QueryRange.hpp"
#include "tsqc/core/TimeSeries.hpp"

namespace tsqc::benchmark {

/* 生成可复现实验查询。seed 固定后，不同方法之间使用一致的点查询和范围查询。 */
class QueryGenerator {
public:
    explicit QueryGenerator(std::uint64_t seed = 42);

    std::vector<double> make_point_queries(const core::TimeSeries& series, std::size_t count) const;
    std::vector<core::QueryRange> make_range_queries(
        const core::TimeSeries& series,
        std::size_t count,
        std::size_t min_points_per_range = 5) const;

private:
    std::uint64_t seed_{42};
};

} // namespace tsqc::benchmark
