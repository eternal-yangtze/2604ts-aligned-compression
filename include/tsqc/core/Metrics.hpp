#pragma once

#include <cstddef>
#include <string>

namespace tsqc::core {

struct Metrics {
    std::string dataset_name;
    std::string series_id;
    std::string scenario_id;
    std::string alignment_group;
    std::string source_id;
    std::string sensor_type;
    bool is_group_aligned_before{true};
    bool is_group_aligned_after{true};
    double shared_grid_ratio_before{1.0};
    double shared_grid_ratio_after{1.0};
    std::string alignment_grid{"series"};
    double group_alignment_error_bound{0.0};
    double eps{0.0};
    std::size_t raw_points{0};
    std::size_t segment_count{0};
    double compression_ratio{0.0};
    double memory_compression_ratio{0.0};
    double logical_compression_ratio{0.0};
    double compressed_bytes_per_point{0.0};
    double avg_segment_error_l2{0.0};
    double avg_segment_gamma_sum{0.0};
    double avg_plato_upper_bound{0.0};
    double cold_eps{0.0};
    std::size_t hot_segment_count{0};
    std::size_t cold_segment_count{0};
    double cold_merge_ratio{1.0};
    double cold_logical_compression_ratio{0.0};
    double cold_memory_compression_ratio{0.0};
    double cold_avg_mean_absolute_error{0.0};
    double cold_avg_max_absolute_error{0.0};
    double cold_avg_plato_upper_bound{0.0};
    double cold_query_speedup{0.0};
    std::string query_type;
    std::size_t query_count{0};
    double mean_absolute_error{0.0};
    double max_absolute_error{0.0};
    double mean_relative_error{0.0};
    double max_relative_error{0.0};
    double raw_query_time_ms{0.0};
    double compressed_query_time_ms{0.0};
    std::string alignment_mode{"aligned"};
    std::string alignment_strategy{"none"};
    double alignment_step{0.0};
    bool is_regular_interval{true};
    bool has_duplicate_timestamps{false};
    bool has_missing_grid_points{false};
    double avg_timestamp_gap{0.0};
    double max_timestamp_gap{0.0};
    double avg_alignment_error_bound{0.0};
    double max_alignment_error_bound{0.0};
    double avg_compression_error_bound{0.0};
    double avg_cold_merge_error_bound{0.0};
    double avg_total_error_bound{0.0};
    double point_alignment_error_bound{0.0};
    double range_sum_alignment_error_bound{0.0};
    double range_avg_alignment_error_bound{0.0};
    double point_total_error_bound{0.0};
    double range_sum_total_error_bound{0.0};
    double range_avg_total_error_bound{0.0};
    double avg_query_error_bound{0.0};
    double matching_distance{0.0};
    std::size_t matching_rank{0};
};

} // namespace tsqc::core
