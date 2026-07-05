#include "catch2_compat.hpp"

#include <filesystem>
#include <fstream>

#include "tsqc/alignment/MultiSourceAlignment.hpp"
#include "tsqc/benchmark/BenchmarkRunner.hpp"
#include "tsqc/config/ExperimentConfig.hpp"
#include "tsqc/io/DatasetLoader.hpp"

namespace {

tsqc::io::MultiSourceSeries make_source(
    const std::string& source_id,
    const std::vector<double>& timestamps,
    const std::vector<double>& values) {
    tsqc::io::MultiSourceSeries source;
    source.scenario_id = "scenario";
    source.source_id = source_id;
    source.sensor_type = "temp";
    source.alignment_group = "scenario_temp";
    source.series = tsqc::core::TimeSeries("scenario", "scenario_temp_" + source_id + "_temp");
    for (std::size_t i = 0; i < timestamps.size(); ++i) {
        source.series.add_point({timestamps[i], values[i]});
    }
    return source;
}

} // namespace

TEST_CASE("multi-source loader parses new csv schema") {
    const auto dir = std::filesystem::temp_directory_path() / "tsqc_multisource_loader";
    std::filesystem::create_directories(dir);
    const auto path = dir / "toy.csv";
    {
        std::ofstream out(path);
        out << "scenario_id,source_id,sensor_type,t,value,raw_time,alignment_group\n";
        out << "sc,s1,temp,0,1,,sc_temp\n";
        out << "sc,s2,temp,0,2,,sc_temp\n";
    }

    tsqc::io::DatasetLoader loader;
    tsqc::io::DatasetLoadOptions options;
    const auto groups = loader.load_multisource(dir, options);
    REQUIRE(groups.size() == 1);
    REQUIRE(groups.front().sources.size() == 2);
    REQUIRE(groups.front().alignment_group == "sc_temp");
}

TEST_CASE("multi-source detector recognizes aligned and unaligned groups") {
    tsqc::alignment::MultiSourceAlignmentDetector detector;

    tsqc::io::MultiSourceGroup aligned;
    aligned.alignment_group = "scenario_temp";
    aligned.sources.push_back(make_source("a", {0.0, 1.0, 2.0, 3.0}, {1.0, 2.0, 3.0, 4.0}));
    aligned.sources.push_back(make_source("b", {0.0, 1.0, 2.0, 3.0}, {2.0, 3.0, 4.0, 5.0}));
    const auto aligned_report = detector.detect(aligned);
    REQUIRE(aligned_report.is_group_aligned);
    REQUIRE(aligned_report.common_timestamp_count == 4);
    REQUIRE(aligned_report.union_timestamp_count == 4);
    REQUIRE(aligned_report.shared_grid_ratio == 1.0);

    tsqc::io::MultiSourceGroup unaligned;
    unaligned.alignment_group = "scenario_temp";
    unaligned.sources.push_back(make_source("a", {0.0, 1.0, 3.0}, {1.0, 2.0, 4.0}));
    unaligned.sources.push_back(make_source("b", {0.0, 2.0, 3.0}, {2.0, 4.0, 5.0}));
    const auto unaligned_report = detector.detect(unaligned);
    REQUIRE(!unaligned_report.is_group_aligned);
    REQUIRE(unaligned_report.common_timestamp_count == 2);
    REQUIRE(unaligned_report.union_timestamp_count == 4);
}

TEST_CASE("multi-source aligner builds union grid with interpolation") {
    tsqc::io::MultiSourceGroup group;
    group.alignment_group = "scenario_temp";
    group.sources.push_back(make_source("a", {0.0, 1.0, 3.0}, {0.0, 1.0, 3.0}));
    group.sources.push_back(make_source("b", {0.0, 2.0, 3.0}, {0.0, 2.0, 3.0}));

    tsqc::alignment::MultiSourceAligner aligner;
    const auto output = aligner.align(
        group,
        tsqc::alignment::AlignmentStrategy::PlatoStyleBounded,
        tsqc::alignment::AlignmentGrid::Union);
    REQUIRE(!output.before.is_group_aligned);
    REQUIRE(output.after.is_group_aligned);
    REQUIRE(output.after.union_timestamp_count == 4);
    REQUIRE(output.sources.size() == 2);
    REQUIRE(output.sources.front().source.series.size() == 4);
    REQUIRE(output.sources.front().alignment_result.alignment_error_max >= 0.0);
}

TEST_CASE("old csv format remains compatible") {
    const auto dir = std::filesystem::temp_directory_path() / "tsqc_old_loader";
    std::filesystem::create_directories(dir);
    const auto path = dir / "toy_cleaned.csv";
    {
        std::ofstream out(path);
        out << "dataset_name,series_id,t,value\n";
        out << "toy,s1,0,1\n";
        out << "toy,s1,1,2\n";
    }

    tsqc::io::DatasetLoader loader;
    const auto series = loader.load(dir);
    REQUIRE(series.size() == 1);
    REQUIRE(series.front().dataset_name() == "toy");
    REQUIRE(series.front().series_id() == "s1");
    REQUIRE(series.front().size() == 2);
}

TEST_CASE("multi-source benchmark runs end to end") {
    const auto dir = std::filesystem::temp_directory_path() / "tsqc_multisource_e2e";
    std::filesystem::create_directories(dir);
    const auto path = dir / "toy.csv";
    {
        std::ofstream out(path);
        out << "scenario_id,source_id,sensor_type,t,value,raw_time,alignment_group\n";
        out << "sc,a,temp,0,0,,sc_temp\n";
        out << "sc,a,temp,1,1,,sc_temp\n";
        out << "sc,a,temp,3,3,,sc_temp\n";
        out << "sc,b,temp,0,0,,sc_temp\n";
        out << "sc,b,temp,2,2,,sc_temp\n";
        out << "sc,b,temp,3,3,,sc_temp\n";
    }

    tsqc::config::ExperimentConfig config;
    config.data_dir = dir;
    config.multi_source = true;
    config.alignment_mode = "group";
    config.alignment_strategy = tsqc::alignment::AlignmentStrategy::PlatoStyleBounded;
    config.alignment_grid = "union";
    config.query_count = 3;
    config.min_points_per_range = 2;

    tsqc::benchmark::BenchmarkRunner runner;
    const auto metrics = runner.run(config);
    REQUIRE(runner.loaded_series_count() == 2);
    REQUIRE(runner.processed_series_count() == 2);
    REQUIRE(metrics.size() == 6);
    REQUIRE(metrics.front().alignment_group == "sc_temp");
    REQUIRE(!metrics.front().is_group_aligned_before);
    REQUIRE(metrics.front().is_group_aligned_after);
}
