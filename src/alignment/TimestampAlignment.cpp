#include "tsqc/alignment/TimestampAlignment.hpp"

#include <stdexcept>

namespace tsqc::alignment {

const char* to_string(TimestampAlignmentMode mode) noexcept {
    switch (mode) {
    case TimestampAlignmentMode::Aligned:
        return "aligned";
    case TimestampAlignmentMode::Unaligned:
        return "unaligned";
    case TimestampAlignmentMode::Mixed:
        return "mixed";
    }
    return "unknown";
}

const char* to_string(AlignmentStrategy strategy) noexcept {
    switch (strategy) {
    case AlignmentStrategy::None:
        return "none";
    case AlignmentStrategy::Nearest:
        return "nearest";
    case AlignmentStrategy::LinearInterpolation:
        return "linear";
    case AlignmentStrategy::PlatoStyleBounded:
        return "plato";
    }
    return "unknown";
}

AlignmentStrategy parse_alignment_strategy(const std::string& value) {
    if (value == "none") {
        return AlignmentStrategy::None;
    }
    if (value == "nearest") {
        return AlignmentStrategy::Nearest;
    }
    if (value == "linear") {
        return AlignmentStrategy::LinearInterpolation;
    }
    if (value == "plato") {
        return AlignmentStrategy::PlatoStyleBounded;
    }
    throw std::runtime_error("Unknown alignment strategy: " + value);
}

AlignmentReference parse_alignment_reference(const std::string& value) {
    if (value == "auto") {
        return AlignmentReference::Auto;
    }
    if (value == "global") {
        return AlignmentReference::Global;
    }
    if (value == "per-series") {
        return AlignmentReference::PerSeries;
    }
    throw std::runtime_error("Unknown alignment reference: " + value);
}

TimestampDisorderPolicy parse_timestamp_disorder_policy(const std::string& value) {
    if (value == "reject") {
        return TimestampDisorderPolicy::Reject;
    }
    if (value == "sort") {
        return TimestampDisorderPolicy::Sort;
    }
    if (value == "skip") {
        return TimestampDisorderPolicy::Skip;
    }
    throw std::runtime_error("Unknown timestamp disorder policy: " + value);
}

} // namespace tsqc::alignment
