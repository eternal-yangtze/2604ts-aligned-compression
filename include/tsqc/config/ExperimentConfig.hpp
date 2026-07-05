#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include "tsqc/alignment/TimestampAlignment.hpp"

namespace tsqc::config {

struct ExperimentConfig {
    std::filesystem::path data_dir{"dataset_afterhandled"};
    double eps{0.01};
    std::size_t query_count{1000};
    std::filesystem::path out_file{"results.csv"};
    std::uint64_t seed{42};
    std::size_t max_series{0};
    std::size_t max_points_per_series{0};
    std::size_t min_points_per_range{10};
    std::vector<std::string> include_datasets;
    std::vector<std::string> exclude_datasets;
    bool enable_cold_merge{false};
    double cold_eps{-1.0};
    double cold_l2_limit{-1.0};
    double cold_gamma_limit{-1.0};
    std::size_t cold_min_segments{2};
    alignment::AlignmentStrategy alignment_strategy{alignment::AlignmentStrategy::None};
    alignment::AlignmentReference alignment_reference{alignment::AlignmentReference::PerSeries};
    alignment::TimestampDisorderPolicy timestamp_disorder_policy{alignment::TimestampDisorderPolicy::Reject};
    double alignment_step{0.0};
    double max_alignment_gap{0.0};
    bool allow_duplicate_timestamps{false};
    bool enable_whole_sequence_matching{false};
    std::size_t topk{1};
    bool multi_source{false};
    std::string alignment_mode{"series"};
    std::string alignment_grid{"union"};
};

} // namespace tsqc::config
