#include "tsqc/io/ResultWriter.hpp"

#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace tsqc::io {

void ResultWriter::write(const std::filesystem::path& out_file, const std::vector<core::Metrics>& metrics) const {
    if (out_file.has_parent_path()) {
        std::filesystem::create_directories(out_file.parent_path());
    }
    std::ofstream out(out_file);
    if (!out) {
        throw std::runtime_error("Failed to open result file: " + out_file.string());
    }

    out << "dataset_name,series_id,scenario_id,alignment_group,source_id,sensor_type,"
           "is_group_aligned_before,is_group_aligned_after,shared_grid_ratio_before,shared_grid_ratio_after,"
           "alignment_grid,group_alignment_error_bound,"
           "eps,raw_points,segment_count,compression_ratio,"
           "memory_compression_ratio,logical_compression_ratio,compressed_bytes_per_point,"
           "avg_segment_error_l2,avg_segment_gamma_sum,avg_plato_upper_bound,"
           "cold_eps,hot_segment_count,cold_segment_count,cold_merge_ratio,"
           "cold_logical_compression_ratio,cold_memory_compression_ratio,"
           "cold_avg_mean_absolute_error,cold_avg_max_absolute_error,"
           "cold_avg_plato_upper_bound,cold_query_speedup,"
           "query_type,query_count,mean_absolute_error,max_absolute_error,"
           "mean_relative_error,max_relative_error,"
           "raw_query_time_ms,compressed_query_time_ms,"
           "alignment_mode,alignment_strategy,alignment_step,is_regular_interval,"
           "has_duplicate_timestamps,has_missing_grid_points,avg_timestamp_gap,max_timestamp_gap,"
           "avg_alignment_error_bound,max_alignment_error_bound,avg_compression_error_bound,"
           "avg_cold_merge_error_bound,avg_total_error_bound,"
           "point_alignment_error_bound,range_sum_alignment_error_bound,range_avg_alignment_error_bound,"
           "point_total_error_bound,range_sum_total_error_bound,range_avg_total_error_bound,"
           "avg_query_error_bound,matching_distance,matching_rank\n";

    for (const auto& m : metrics) {
        out << m.dataset_name << ','
            << m.series_id << ','
            << m.scenario_id << ','
            << m.alignment_group << ','
            << m.source_id << ','
            << m.sensor_type << ','
            << (m.is_group_aligned_before ? 1 : 0) << ','
            << (m.is_group_aligned_after ? 1 : 0) << ','
            << m.shared_grid_ratio_before << ','
            << m.shared_grid_ratio_after << ','
            << m.alignment_grid << ','
            << m.group_alignment_error_bound << ','
            << m.eps << ','
            << m.raw_points << ','
            << m.segment_count << ','
            << m.compression_ratio << ','
            << m.memory_compression_ratio << ','
            << m.logical_compression_ratio << ','
            << m.compressed_bytes_per_point << ','
            << m.avg_segment_error_l2 << ','
            << m.avg_segment_gamma_sum << ','
            << m.avg_plato_upper_bound << ','
            << m.cold_eps << ','
            << m.hot_segment_count << ','
            << m.cold_segment_count << ','
            << m.cold_merge_ratio << ','
            << m.cold_logical_compression_ratio << ','
            << m.cold_memory_compression_ratio << ','
            << m.cold_avg_mean_absolute_error << ','
            << m.cold_avg_max_absolute_error << ','
            << m.cold_avg_plato_upper_bound << ','
            << m.cold_query_speedup << ','
            << m.query_type << ','
            << m.query_count << ','
            << m.mean_absolute_error << ','
            << m.max_absolute_error << ','
            << m.mean_relative_error << ','
            << m.max_relative_error << ','
            << m.raw_query_time_ms << ','
            << m.compressed_query_time_ms << ','
            << m.alignment_mode << ','
            << m.alignment_strategy << ','
            << m.alignment_step << ','
            << (m.is_regular_interval ? 1 : 0) << ','
            << (m.has_duplicate_timestamps ? 1 : 0) << ','
            << (m.has_missing_grid_points ? 1 : 0) << ','
            << m.avg_timestamp_gap << ','
            << m.max_timestamp_gap << ','
            << m.avg_alignment_error_bound << ','
            << m.max_alignment_error_bound << ','
            << m.avg_compression_error_bound << ','
            << m.avg_cold_merge_error_bound << ','
            << m.avg_total_error_bound << ','
            << m.point_alignment_error_bound << ','
            << m.range_sum_alignment_error_bound << ','
            << m.range_avg_alignment_error_bound << ','
            << m.point_total_error_bound << ','
            << m.range_sum_total_error_bound << ','
            << m.range_avg_total_error_bound << ','
            << m.avg_query_error_bound << ','
            << m.matching_distance << ','
            << m.matching_rank << '\n';
    }
}

} // namespace tsqc::io
