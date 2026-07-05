#pragma once

#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

#include "tsqc/core/TimeSeries.hpp"

namespace tsqc::io {

struct DatasetLoadOptions {
    std::size_t max_series{0};
    std::size_t max_points_per_series{0};
    std::vector<std::string> include_datasets;
    std::vector<std::string> exclude_datasets;
};

struct MultiSourceRecord {
    std::string scenario_id;
    std::string source_id;
    std::string sensor_type;
    core::TimePoint point;
    std::string raw_time;
    std::string alignment_group;
};

struct MultiSourceSeries {
    std::string scenario_id;
    std::string source_id;
    std::string sensor_type;
    std::string raw_time_hint;
    std::string alignment_group;
    core::TimeSeries series;
};

struct MultiSourceGroup {
    std::string alignment_group;
    std::vector<MultiSourceSeries> sources;
};

class DatasetLoader {
public:
    DatasetLoader() = default;

    std::vector<core::TimeSeries> load(const std::filesystem::path& data_dir) const;
    std::vector<core::TimeSeries> load(const std::filesystem::path& data_dir, const DatasetLoadOptions& options) const;

    std::vector<MultiSourceGroup> load_multisource(
        const std::filesystem::path& data_dir,
        const DatasetLoadOptions& options) const;
};

} // namespace tsqc::io
