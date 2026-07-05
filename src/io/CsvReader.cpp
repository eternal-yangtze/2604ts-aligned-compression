#include "tsqc/io/CsvReader.hpp"

#include <fstream>
#include <sstream>
#include <stdexcept>

namespace tsqc::io {

std::vector<CsvRecord> CsvReader::read_file(const std::filesystem::path& file_path) const {
    std::ifstream in(file_path);
    if (!in) {
        throw std::runtime_error("Failed to open CSV file: " + file_path.string());
    }

    std::vector<CsvRecord> records;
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
        }
        records.push_back(parse_line(line));
    }
    return records;
}

CsvRecord CsvReader::parse_line(const std::string& line) {
    std::stringstream ss(line);
    std::string dataset_name;
    std::string series_id;
    std::string t_text;
    std::string value_text;

    if (!std::getline(ss, dataset_name, ',') ||
        !std::getline(ss, series_id, ',') ||
        !std::getline(ss, t_text, ',') ||
        !std::getline(ss, value_text, ',')) {
        throw std::runtime_error("Invalid CSV row, expected dataset_name,series_id,t,value: " + line);
    }

    CsvRecord record;
    record.dataset_name = dataset_name;
    record.series_id = series_id;
    record.point = core::TimePoint(std::stod(t_text), std::stod(value_text));
    return record;
}

} // namespace tsqc::io
