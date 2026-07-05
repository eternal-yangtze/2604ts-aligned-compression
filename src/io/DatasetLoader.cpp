#include "tsqc/io/DatasetLoader.hpp"

#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <tuple>
#include <utility>

#include "tsqc/io/CsvReader.hpp"

namespace tsqc::io {

namespace {

std::vector<std::filesystem::directory_entry> csv_files_by_size(const std::filesystem::path& data_dir) {
    if (!std::filesystem::exists(data_dir)) {
        throw std::runtime_error("Data directory does not exist: " + data_dir.string());
    }

    std::vector<std::filesystem::directory_entry> files;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(data_dir)) {
        if (entry.is_regular_file() && entry.path().extension() == ".csv") {
            files.push_back(entry);
        }
    }
    std::sort(files.begin(), files.end(), [](const auto& lhs, const auto& rhs) {
        return lhs.file_size() < rhs.file_size();
    });
    return files;
}

std::vector<std::string> split_csv_line(const std::string& line) {
    std::vector<std::string> columns;
    std::stringstream ss(line);
    std::string item;
    while (std::getline(ss, item, ',')) {
        columns.push_back(item);
    }
    return columns;
}

bool is_multisource_header(const std::string& line) {
    return line.find("scenario_id") != std::string::npos &&
           line.find("source_id") != std::string::npos &&
           line.find("alignment_group") != std::string::npos;
}

MultiSourceRecord parse_multisource_line(const std::string& line) {
    const auto columns = split_csv_line(line);
    if (columns.size() < 7) {
        throw std::runtime_error(
            "Invalid multi-source CSV row, expected scenario_id,source_id,sensor_type,t,value,raw_time,alignment_group: " +
            line);
    }

    MultiSourceRecord record;
    record.scenario_id = columns[0];
    record.source_id = columns[1];
    record.sensor_type = columns[2];
    record.point = core::TimePoint(std::stod(columns[3]), std::stod(columns[4]));
    record.raw_time = columns[5];
    record.alignment_group = columns[6];
    return record;
}

std::string make_multisource_series_id(const MultiSourceRecord& record) {
    return record.alignment_group + "_" + record.source_id + "_" + record.sensor_type;
}

} // namespace

std::vector<core::TimeSeries> DatasetLoader::load(const std::filesystem::path& data_dir) const {
    return load(data_dir, DatasetLoadOptions{});
}

std::vector<core::TimeSeries> DatasetLoader::load(const std::filesystem::path& data_dir, const DatasetLoadOptions& options) const {
    std::map<std::pair<std::string, std::string>, core::TimeSeries> grouped;
    std::set<std::string> include(options.include_datasets.begin(), options.include_datasets.end());
    std::set<std::string> exclude(options.exclude_datasets.begin(), options.exclude_datasets.end());

    bool stop = false;
    for (const auto& entry : csv_files_by_size(data_dir)) {
        if (stop) {
            break;
        }

        std::ifstream in(entry.path());
        if (!in) {
            throw std::runtime_error("Failed to open CSV file: " + entry.path().string());
        }

        std::string line;
        bool first_line = true;
        while (std::getline(in, line)) {
            if (line.empty()) {
                continue;
            }
            if (first_line) {
                first_line = false;
                if (line.find("dataset_name") != std::string::npos) {
                    continue;
                }
                if (is_multisource_header(line)) {
                    continue;
                }
            }

            CsvRecord record;
            if (line.find(',') != std::string::npos) {
                const auto columns = split_csv_line(line);
                if (columns.size() >= 7) {
                    const auto multi = parse_multisource_line(line);
                    record.dataset_name = multi.scenario_id;
                    record.series_id = make_multisource_series_id(multi);
                    record.point = multi.point;
                } else {
                    record = CsvReader::parse_line(line);
                }
            } else {
                continue;
            }

            if (!include.empty() && include.find(record.dataset_name) == include.end()) {
                continue;
            }
            if (exclude.find(record.dataset_name) != exclude.end()) {
                continue;
            }

            const auto key = std::make_pair(record.dataset_name, record.series_id);
            const auto existing = grouped.find(key);
            if (existing == grouped.end() && options.max_series != 0 && grouped.size() >= options.max_series) {
                stop = true;
                break;
            }

            auto [it, inserted] = grouped.emplace(key, core::TimeSeries(record.dataset_name, record.series_id));
            (void)inserted;
            if (options.max_points_per_series != 0 && it->second.size() >= options.max_points_per_series) {
                continue;
            }
            it->second.add_point(record.point);
        }
    }

    std::vector<core::TimeSeries> series;
    series.reserve(grouped.size());
    for (auto& item : grouped) {
        auto& points = item.second.points();
        std::stable_sort(points.begin(), points.end(), [](const core::TimePoint& lhs, const core::TimePoint& rhs) {
            return lhs.t < rhs.t;
        });
        series.push_back(std::move(item.second));
    }
    return series;
}

std::vector<MultiSourceGroup> DatasetLoader::load_multisource(
    const std::filesystem::path& data_dir,
    const DatasetLoadOptions& options) const {
    std::set<std::string> include(options.include_datasets.begin(), options.include_datasets.end());
    std::set<std::string> exclude(options.exclude_datasets.begin(), options.exclude_datasets.end());
    using SeriesKey = std::tuple<std::string, std::string, std::string, std::string>;
    std::map<SeriesKey, MultiSourceSeries> grouped_sources;

    bool stop = false;
    for (const auto& entry : csv_files_by_size(data_dir)) {
        if (stop) {
            break;
        }

        std::ifstream in(entry.path());
        if (!in) {
            throw std::runtime_error("Failed to open CSV file: " + entry.path().string());
        }

        std::string line;
        bool first_line = true;
        bool multisource_file = false;
        while (std::getline(in, line)) {
            if (line.empty()) {
                continue;
            }
            if (first_line) {
                first_line = false;
                multisource_file = is_multisource_header(line);
                if (line.find("dataset_name") != std::string::npos || multisource_file) {
                    continue;
                }
            }
            if (!multisource_file) {
                continue;
            }

            const auto record = parse_multisource_line(line);
            if (!include.empty() && include.find(record.scenario_id) == include.end()) {
                continue;
            }
            if (exclude.find(record.scenario_id) != exclude.end()) {
                continue;
            }

            const SeriesKey key{record.alignment_group, record.scenario_id, record.source_id, record.sensor_type};
            const auto existing = grouped_sources.find(key);
            if (existing == grouped_sources.end() && options.max_series != 0 &&
                grouped_sources.size() >= options.max_series) {
                stop = true;
                break;
            }

            auto [it, inserted] = grouped_sources.emplace(key, MultiSourceSeries{});
            if (inserted) {
                it->second.scenario_id = record.scenario_id;
                it->second.source_id = record.source_id;
                it->second.sensor_type = record.sensor_type;
                it->second.raw_time_hint = record.raw_time;
                it->second.alignment_group = record.alignment_group;
                it->second.series = core::TimeSeries(record.scenario_id, make_multisource_series_id(record));
            }
            if (options.max_points_per_series != 0 && it->second.series.size() >= options.max_points_per_series) {
                continue;
            }
            it->second.series.add_point(record.point);
        }
    }

    std::map<std::string, MultiSourceGroup> by_group;
    for (auto& item : grouped_sources) {
        auto& source = item.second;
        auto& points = source.series.points();
        std::stable_sort(points.begin(), points.end(), [](const core::TimePoint& lhs, const core::TimePoint& rhs) {
            return lhs.t < rhs.t;
        });
        auto [it, inserted] = by_group.emplace(source.alignment_group, MultiSourceGroup{});
        if (inserted) {
            it->second.alignment_group = source.alignment_group;
        }
        it->second.sources.push_back(std::move(source));
    }

    std::vector<MultiSourceGroup> groups;
    groups.reserve(by_group.size());
    for (auto& item : by_group) {
        groups.push_back(std::move(item.second));
    }
    return groups;
}

} // namespace tsqc::io
