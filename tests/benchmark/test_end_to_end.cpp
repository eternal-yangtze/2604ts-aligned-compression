#include "catch2_compat.hpp"

#include <cmath>
#include <filesystem>
#include <fstream>

#include "tsqc/benchmark/BenchmarkRunner.hpp"
#include "tsqc/compression/StreamingPLACompressor.hpp"
#include "tsqc/config/ExperimentConfig.hpp"
#include "tsqc/io/DatasetLoader.hpp"
#include "tsqc/io/ResultWriter.hpp"
#include "tsqc/query/CompressedQueryEngine.hpp"
#include "tsqc/query/TruthQueryEngine.hpp"

TEST_CASE("end to end toy dataset writes non-empty results") {
    const auto root = std::filesystem::current_path() / "tsqc_e2e_data";
    const auto data_dir = root / "dataset_afterhandled";
    std::filesystem::create_directories(data_dir);

    const auto csv_path = data_dir / "toy_cleaned.csv";
    {
        std::ofstream out(csv_path);
        out << "dataset_name,series_id,t,value\n";
        out << "toy,s1,0,1\n";
        out << "toy,s1,1,3\n";
        out << "toy,s1,2,5\n";
        out << "toy,s1,3,7\n";
    }

    tsqc::config::ExperimentConfig config;
    config.data_dir = data_dir;
    config.eps = 0.0;
    config.query_count = 4;
    config.out_file = root / "results.csv";

    tsqc::benchmark::BenchmarkRunner runner;
    const auto metrics = runner.run(config);
    tsqc::io::ResultWriter writer;
    writer.write(config.out_file, metrics);

    REQUIRE(runner.loaded_series_count() == 1);
    REQUIRE(runner.processed_series_count() == 1);
    REQUIRE(metrics.size() == 3);
    REQUIRE(std::filesystem::exists(config.out_file));
    REQUIRE(std::filesystem::file_size(config.out_file) > 0);

    std::ifstream in(config.out_file);
    std::string header;
    std::getline(in, header);
    REQUIRE(header.find("mean_absolute_error") != std::string::npos);
    REQUIRE(header.find("max_absolute_error") != std::string::npos);
}

TEST_CASE("linear toy data has near-zero compressed point query error") {
    tsqc::core::TimeSeries series("toy", "s1");
    series.add_point({0.0, 1.0});
    series.add_point({1.0, 3.0});
    series.add_point({2.0, 5.0});
    series.add_point({3.0, 7.0});

    tsqc::compression::StreamingPLACompressor compressor(0.0);
    compressor.reset(series.dataset_name(), series.series_id());
    for (const auto& point : series.points()) {
        compressor.append(point);
    }
    const auto segments = compressor.finish();

    tsqc::query::TruthQueryEngine truth(series);
    tsqc::query::CompressedQueryEngine ours(segments);
    REQUIRE(segments.size() == 1);
    REQUIRE(std::abs(truth.point_query(2.0) - ours.point_query(2.0)) <= 1e-9);
}
