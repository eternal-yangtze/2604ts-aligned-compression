#include "catch2_compat.hpp"

#include <cmath>

#include "tsqc/benchmark/MetricsCollector.hpp"
#include "tsqc/benchmark/QueryGenerator.hpp"
#include "tsqc/alignment/TimestampAlignment.hpp"

TEST_CASE("query generator handles empty series") {
    tsqc::core::TimeSeries series("demo", "s1");
    tsqc::benchmark::QueryGenerator generator(42);
    REQUIRE(generator.make_point_queries(series, 10).empty());
    REQUIRE(generator.make_range_queries(series, 10).empty());
}

TEST_CASE("query generator range queries cover original points") {
    tsqc::core::TimeSeries series("toy", "s1");
    for (int i = 0; i < 10; ++i) {
        series.add_point({static_cast<double>(i), static_cast<double>(i)});
    }

    tsqc::benchmark::QueryGenerator generator(42);
    const auto ranges = generator.make_range_queries(series, 20, 5);
    REQUIRE(ranges.size() == 20);
    for (const auto& range : ranges) {
        std::size_t covered = 0;
        for (const auto& point : series.points()) {
            if (range.l <= point.t && point.t <= range.r) {
                ++covered;
            }
        }
        REQUIRE(covered >= 5);
    }
}

TEST_CASE("metrics collector handles zero truth without nan or inf") {
    tsqc::core::TimeSeries series("toy", "s1");
    series.add_point({0.0, 0.0});

    tsqc::benchmark::MetricsCollector collector;
    std::vector<tsqc::core::Segment> segments;
    segments.emplace_back(0.0, 0.0, 0.0, 0.0, 1);
    tsqc::alignment::AlignmentResult alignment_result;
    const auto metrics = collector.collect(
        series,
        0.01,
        segments,
        segments,
        0.02,
        alignment_result,
        tsqc::alignment::AlignmentStrategy::None,
        0.0,
        0,
        "point_query",
        {0.0, 0.0},
        {0.0, 2.0},
        1.0,
        1.0);

    REQUIRE(std::isfinite(metrics.mean_absolute_error));
    REQUIRE(std::isfinite(metrics.max_absolute_error));
    REQUIRE(std::isfinite(metrics.mean_relative_error));
    REQUIRE(std::isfinite(metrics.max_relative_error));
}
