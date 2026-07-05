#include "catch2_compat.hpp"

#include <cmath>

#include "tsqc/alignment/TimestampAligner.hpp"

TEST_CASE("timestamp aligner nearest linear and plato strategies produce output") {
    tsqc::core::TimeSeries series("toy", "s1");
    series.add_point({0.0, 0.0});
    series.add_point({1.0, 2.0});
    series.add_point({3.0, 6.0});

    tsqc::alignment::TimestampAligner aligner;

    tsqc::alignment::AlignmentOptions nearest;
    nearest.strategy = tsqc::alignment::AlignmentStrategy::Nearest;
    nearest.alignment_step = 1.0;
    const auto [nearest_series, nearest_result] = aligner.align(series, nearest);
    REQUIRE(nearest_series.size() == 4);
    REQUIRE(std::isfinite(nearest_result.alignment_error_sum));

    tsqc::alignment::AlignmentOptions linear;
    linear.strategy = tsqc::alignment::AlignmentStrategy::LinearInterpolation;
    linear.alignment_step = 1.0;
    const auto [linear_series, linear_result] = aligner.align(series, linear);
    REQUIRE(linear_series.size() == 4);
    REQUIRE(linear_result.alignment_error_sum == 0.0);

    tsqc::alignment::AlignmentOptions plato;
    plato.strategy = tsqc::alignment::AlignmentStrategy::PlatoStyleBounded;
    plato.alignment_step = 1.0;
    const auto [plato_series, plato_result] = aligner.align(series, plato);
    REQUIRE(plato_series.size() == 4);
    REQUIRE(plato_result.alignment_error_max > 0.0);
}

TEST_CASE("timestamp aligner handles disorder policies") {
    tsqc::core::TimeSeries series("toy", "bad");
    series.add_point({1.0, 1.0});
    series.add_point({0.0, 0.0});
    series.add_point({2.0, 2.0});

    tsqc::alignment::TimestampAligner aligner;
    tsqc::alignment::AlignmentOptions sort_options;
    sort_options.strategy = tsqc::alignment::AlignmentStrategy::None;
    sort_options.disorder_policy = tsqc::alignment::TimestampDisorderPolicy::Sort;
    const auto [sorted, sorted_result] = aligner.align(series, sort_options);
    REQUIRE(sorted.size() == 3);
    REQUIRE(!sorted_result.report.is_monotonic);

    tsqc::alignment::AlignmentOptions skip_options;
    skip_options.strategy = tsqc::alignment::AlignmentStrategy::None;
    skip_options.disorder_policy = tsqc::alignment::TimestampDisorderPolicy::Skip;
    const auto [skipped, skipped_result] = aligner.align(series, skip_options);
    REQUIRE(skipped.size() == 2);
    REQUIRE(!skipped_result.report.is_monotonic);
}
