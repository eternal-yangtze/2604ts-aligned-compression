#pragma once

#include "tsqc/config/ExperimentConfig.hpp"

namespace tsqc::config {

class CommandLineOptions {
public:
    CommandLineOptions() = default;

    ExperimentConfig parse(int argc, char** argv) const;
    static const char* usage() noexcept;
};

} // namespace tsqc::config
