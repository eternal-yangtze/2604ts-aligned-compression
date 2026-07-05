#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "tsqc/core/TimePoint.hpp"

namespace tsqc::io {

struct CsvRecord {
    std::string dataset_name;
    std::string series_id;
    core::TimePoint point;
};

class CsvReader {
public:
    CsvReader() = default;

    std::vector<CsvRecord> read_file(const std::filesystem::path& file_path) const;
    static CsvRecord parse_line(const std::string& line);

};

} // namespace tsqc::io
