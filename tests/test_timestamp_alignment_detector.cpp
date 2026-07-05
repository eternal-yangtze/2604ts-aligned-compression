#include "catch2_compat.hpp"

#include "tsqc/alignment/TimestampAlignmentDetector.hpp"

TEST_CASE("timestamp alignment detector recognizes regular aligned series") {
    tsqc::core::TimeSeries series("toy", "s1");
    series.add_point({0.0, 1.0});
    series.add_point({1.0, 2.0});
    series.add_point({2.0, 3.0});

    tsqc::alignment::TimestampAlignmentDetector detector;
    const auto report = detector.detect(series);

    REQUIRE(report.mode == tsqc::alignment::TimestampAlignmentMode::Aligned);
    REQUIRE(report.is_regular_interval);
    REQUIRE(!report.has_missing_grid_points);
}

TEST_CASE("timestamp alignment detector recognizes missing and duplicate timestamps") {
    tsqc::core::TimeSeries missing("toy", "missing");
    missing.add_point({0.0, 1.0});
    missing.add_point({1.0, 2.0});
    missing.add_point({3.0, 4.0});

    tsqc::alignment::TimestampAlignmentDetector detector;
    const auto missing_report = detector.detect(missing);
    REQUIRE(missing_report.mode == tsqc::alignment::TimestampAlignmentMode::Unaligned);
    REQUIRE(missing_report.has_missing_grid_points);

    tsqc::core::TimeSeries duplicate("toy", "dup");
    duplicate.add_point({0.0, 1.0});
    duplicate.add_point({1.0, 2.0});
    duplicate.add_point({1.0, 3.0});
    const auto duplicate_report = detector.detect(duplicate);
    REQUIRE(duplicate_report.has_duplicate_timestamps);
}
