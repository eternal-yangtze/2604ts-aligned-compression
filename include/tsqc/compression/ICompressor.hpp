#pragma once

#include <string>
#include <vector>

#include "tsqc/core/Segment.hpp"
#include "tsqc/core/TimePoint.hpp"

namespace tsqc::compression {

class ICompressor {
public:
    virtual ~ICompressor() = default;

    virtual void reset(std::string dataset_name, std::string series_id) = 0;
    virtual void append(const core::TimePoint& point) = 0;
    virtual std::vector<core::Segment> finish() = 0;
};

} // namespace tsqc::compression
