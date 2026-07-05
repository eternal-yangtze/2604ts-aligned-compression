#include "catch2_compat.hpp"

#include <filesystem>
#include <fstream>
#include <set>
#include <vector>

#include "tsqc/alignment/MultiSourceAlignment.hpp"
#include "tsqc/io/DatasetLoader.hpp"

namespace {

tsqc::io::MultiSourceSeries validation_source(
    const std::string& source_id,
    const std::vector<double>& timestamps) {
    tsqc::io::MultiSourceSeries source;
    source.scenario_id = "validation";
    source.source_id = source_id;
    source.sensor_type = "temp";
    source.alignment_group = "validation_temp";
    source.series = tsqc::core::TimeSeries("validation", "validation_temp_" + source_id + "_temp");
    for (const auto t : timestamps) {
        source.series.add_point({t, t * 2.0});
    }
    return source;
}

std::set<double> timestamps_of(const tsqc::core::TimeSeries& series) {
    std::set<double> timestamps;
    for (const auto& point : series.points()) {
        timestamps.insert(point.t);
    }
    return timestamps;
}

bool strictly_increasing_without_duplicates(const tsqc::core::TimeSeries& series) {
    const auto& points = series.points();
    for (std::size_t i = 1; i < points.size(); ++i) {
        if (points[i - 1].t >= points[i].t) {
            return false;
        }
    }
    return timestamps_of(series).size() == series.size();
}

} // namespace

TEST_CASE("validation detector marks identical timestamp sets as aligned") {
    tsqc::io::MultiSourceGroup group;
    group.alignment_group = "validation_temp";
    group.sources.push_back(validation_source("a", {0.0, 1.0, 2.0, 3.0}));
    group.sources.push_back(validation_source("b", {0.0, 1.0, 2.0, 3.0}));

    tsqc::alignment::MultiSourceAlignmentDetector detector;
    const auto report = detector.detect(group);
    REQUIRE(report.is_group_aligned);
    REQUIRE(report.common_timestamp_count == report.union_timestamp_count);
    REQUIRE(report.shared_grid_ratio == 1.0);
}

TEST_CASE("validation detector marks clean mismatched timestamp sets as unaligned") {
    tsqc::io::MultiSourceGroup group;
    group.alignment_group = "validation_temp";
    group.sources.push_back(validation_source("a", {0.0, 1.0, 3.0}));
    group.sources.push_back(validation_source("b", {0.0, 2.0, 3.0}));

    REQUIRE(strictly_increasing_without_duplicates(group.sources[0].series));
    REQUIRE(strictly_increasing_without_duplicates(group.sources[1].series));

    tsqc::alignment::MultiSourceAlignmentDetector detector;
    const auto report = detector.detect(group);
    REQUIRE(!report.is_group_aligned);
    REQUIRE(report.common_timestamp_count == 2);
    REQUIRE(report.union_timestamp_count == 4);
    REQUIRE(report.shared_grid_ratio < 1.0);
}

TEST_CASE("validation union grid alignment produces matching timestamp sets") {
    tsqc::io::MultiSourceGroup group;
    group.alignment_group = "validation_temp";
    group.sources.push_back(validation_source("a", {0.0, 1.0, 3.0}));
    group.sources.push_back(validation_source("b", {0.0, 2.0, 3.0}));

    tsqc::alignment::MultiSourceAligner aligner;
    const auto output = aligner.align(
        group,
        tsqc::alignment::AlignmentStrategy::PlatoStyleBounded,
        tsqc::alignment::AlignmentGrid::Union);

    REQUIRE(!output.before.is_group_aligned);
    REQUIRE(output.after.is_group_aligned);
    REQUIRE(output.after.shared_grid_ratio == 1.0);
    REQUIRE(output.sources.size() == 2);
    REQUIRE(timestamps_of(output.sources[0].source.series) == timestamps_of(output.sources[1].source.series));
}

TEST_CASE("validation unaligned fixture is not dirty data") {
    const auto a = validation_source("a", {0.0, 1.0, 3.0});
    const auto b = validation_source("b", {0.0, 2.0, 3.0});
    REQUIRE(strictly_increasing_without_duplicates(a.series));
    REQUIRE(strictly_increasing_without_duplicates(b.series));
    REQUIRE(timestamps_of(a.series) != timestamps_of(b.series));
}

TEST_CASE("validation keeps old csv loader compatibility") {
    const auto dir = std::filesystem::temp_directory_path() / "tsqc_validation_old_csv";
    std::filesystem::create_directories(dir);
    const auto path = dir / "legacy_cleaned.csv";
    {
        std::ofstream out(path);
        out << "dataset_name,series_id,t,value\n";
        out << "legacy,s1,0,1\n";
        out << "legacy,s1,1,2\n";
        out << "legacy,s2,0,3\n";
    }

    tsqc::io::DatasetLoader loader;
    const auto series = loader.load(dir);
    REQUIRE(series.size() == 2);
}
