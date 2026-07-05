#include "catch2_compat.hpp"

#include <cmath>

#include "tsqc/compression/HybridCompressionSystem.hpp"
#include "tsqc/query/PlatoQueryErrorEngine.hpp"
#include "tsqc/query_workload/QueryWorkload.hpp"

namespace {

tsqc::core::TimeSeries make_quadratic_series() {
    tsqc::core::TimeSeries series("toy", "quadratic");
    for (int i = 0; i < 12; ++i) {
        const double t = static_cast<double>(i);
        series.add_point({t, t * t + 1.0});
    }
    return series;
}

} // namespace

TEST_CASE("hybrid system switches hot and cold by frequency") {
    const auto series = make_quadratic_series();
    tsqc::compression::HybridCompressionConfig config;
    config.hot_eps = 0.01;
    config.cold_eps = 0.01;
    config.hot_frequency_threshold = 10;
    tsqc::compression::HybridCompressionSystem system;

    const auto cold = system.compress(series, 9, config);
    const auto hot = system.compress(series, 10, config);
    REQUIRE(cold.tier == tsqc::compression::CompressionTier::ColdPLA);
    REQUIRE(hot.tier == tsqc::compression::CompressionTier::HotLearned);
}

TEST_CASE("unified compression metrics use compressed over raw definitions") {
    const auto series = make_quadratic_series();
    tsqc::compression::HybridCompressionConfig config;
    config.hot_frequency_threshold = 1;
    tsqc::compression::HybridCompressionSystem system;
    const auto compressed = system.compress(series, 5, config);

    REQUIRE(compressed.logical_compression_ratio() >= 0.0);
    REQUIRE(compressed.physical_compression_ratio() >= 0.0);
    REQUIRE(compressed.bits_per_point() > 0.0);
    REQUIRE(compressed.segment_density() > 0.0);
}

TEST_CASE("hot learned baseline improves quadratic point accuracy over PLA") {
    const auto series = make_quadratic_series();
    tsqc::compression::HybridCompressionConfig config;
    config.hot_eps = 20.0;
    config.cold_eps = 20.0;
    config.hot_frequency_threshold = 10;
    config.enable_cold_merge = false;
    tsqc::compression::HybridCompressionSystem system;
    const auto pla = system.compress(series, 0, config);
    const auto proposed = system.compress(series, 10, config);
    tsqc::query::PlatoQueryErrorEngine pla_engine(pla.segments);
    tsqc::query::PlatoQueryErrorEngine proposed_engine(proposed.segments);

    double pla_error = 0.0;
    double proposed_error = 0.0;
    for (const auto& point : series.points()) {
        pla_error += std::abs(pla_engine.point_query(point.t).query_value - point.value);
        proposed_error += std::abs(proposed_engine.point_query(point.t).query_value - point.value);
    }
    REQUIRE(proposed_error <= pla_error + 1e-9);
}

TEST_CASE("query workload monitor records default mix and frequency") {
    tsqc::query_workload::QueryFrequencyMonitor monitor;
    monitor.record("s1", tsqc::query_workload::QueryKind::Point, 4);
    monitor.record("s1", tsqc::query_workload::QueryKind::RangeSum, 4);
    monitor.record("s1", tsqc::query_workload::QueryKind::RangeAvg, 2);
    const auto mix = monitor.default_mix();
    REQUIRE(monitor.frequency("s1") == 10);
    REQUIRE(std::abs(mix.point_ratio - 0.4) <= 1e-12);
    REQUIRE(std::abs(mix.range_sum_ratio - 0.4) <= 1e-12);
    REQUIRE(std::abs(mix.range_avg_ratio - 0.2) <= 1e-12);
}
