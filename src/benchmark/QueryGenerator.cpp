#include "tsqc/benchmark/QueryGenerator.hpp"

#include <algorithm>
#include <random>

namespace tsqc::benchmark {

QueryGenerator::QueryGenerator(std::uint64_t seed) : seed_(seed) {}

std::vector<double> QueryGenerator::make_point_queries(const core::TimeSeries& series, std::size_t count) const {
    std::vector<double> queries;
    if (series.empty() || count == 0) {
        return queries;
    }

    const double min_t = series.start_time();
    const double max_t = series.end_time();
    std::mt19937_64 rng(seed_);
    std::uniform_real_distribution<double> dist(min_t, max_t);
    queries.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        queries.push_back(dist(rng));
    }
    return queries;
}

std::vector<core::QueryRange> QueryGenerator::make_range_queries(
    const core::TimeSeries& series,
    std::size_t count,
    std::size_t min_points_per_range) const {
    std::vector<core::QueryRange> queries;
    if (series.empty() || count == 0) {
        return queries;
    }

    const auto& points = series.points();
    const std::size_t required = std::max<std::size_t>(1, std::min(min_points_per_range, points.size()));
    std::mt19937_64 rng(seed_ + 1);
    std::uniform_int_distribution<std::size_t> start_dist(0, points.size() - required);
    queries.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        const std::size_t start = start_dist(rng);
        const std::size_t max_end = points.size() - 1;
        std::uniform_int_distribution<std::size_t> end_dist(start + required - 1, max_end);
        const std::size_t end = end_dist(rng);
        queries.emplace_back(points[start].t, points[end].t);
    }
    return queries;
}

} // namespace tsqc::benchmark
