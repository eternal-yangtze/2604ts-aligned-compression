#include "catch2_compat.hpp"

#include "tsqc/config/CommandLineOptions.hpp"

TEST_CASE("command line options parse stage five limits") {
    const char* argv[] = {
        "ts_compress",
        "--data",
        "dataset_afterhandled",
        "--eps",
        "0.01",
        "--queries",
        "100",
        "--out",
        "results_smoke.csv",
        "--max-series",
        "6",
        "--max-points-per-series",
        "50000",
        "--min-points-per-range",
        "12",
        "--include-dataset",
        "Wafer,CricketX",
        "--exclude-dataset",
        "Bitcoin",
        "--seed",
        "7",
        "--enable-cold-merge",
        "--cold-eps",
        "0.02",
        "--cold-l2-limit",
        "10",
        "--cold-gamma-limit",
        "20",
        "--cold-min-segments",
        "3",
        "--alignment-strategy",
        "plato",
        "--alignment-step",
        "auto",
        "--alignment-reference",
        "per-series",
        "--max-alignment-gap",
        "5",
        "--timestamp-disorder-policy",
        "sort",
        "--enable-whole-sequence-matching",
        "--topk",
        "1",
        "--multi-source",
        "--alignment-mode",
        "group",
        "--alignment-grid",
        "union",
    };

    tsqc::config::CommandLineOptions options;
    const auto config = options.parse(static_cast<int>(sizeof(argv) / sizeof(argv[0])), const_cast<char**>(argv));

    REQUIRE(config.data_dir == "dataset_afterhandled");
    REQUIRE(config.eps == 0.01);
    REQUIRE(config.query_count == 100);
    REQUIRE(config.out_file == "results_smoke.csv");
    REQUIRE(config.max_series == 6);
    REQUIRE(config.max_points_per_series == 50000);
    REQUIRE(config.min_points_per_range == 12);
    REQUIRE(config.include_datasets.size() == 2);
    REQUIRE(config.exclude_datasets.size() == 1);
    REQUIRE(config.seed == 7);
    REQUIRE(config.enable_cold_merge);
    REQUIRE(config.cold_eps == 0.02);
    REQUIRE(config.cold_l2_limit == 10.0);
    REQUIRE(config.cold_gamma_limit == 20.0);
    REQUIRE(config.cold_min_segments == 3);
    REQUIRE(config.alignment_strategy == tsqc::alignment::AlignmentStrategy::PlatoStyleBounded);
    REQUIRE(config.alignment_step == 0.0);
    REQUIRE(config.max_alignment_gap == 5.0);
    REQUIRE(config.timestamp_disorder_policy == tsqc::alignment::TimestampDisorderPolicy::Sort);
    REQUIRE(config.enable_whole_sequence_matching);
    REQUIRE(config.topk == 1);
    REQUIRE(config.multi_source);
    REQUIRE(config.alignment_mode == "group");
    REQUIRE(config.alignment_grid == "union");
}
