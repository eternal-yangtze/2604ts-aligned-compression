#pragma once

#include <filesystem>
#include <vector>

#include "tsqc/core/Metrics.hpp"

namespace tsqc::io {

class ResultWriter {
public:
    ResultWriter() = default;

    void write(const std::filesystem::path& out_file, const std::vector<core::Metrics>& metrics) const;
};

} // namespace tsqc::io
