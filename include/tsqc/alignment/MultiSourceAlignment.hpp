#pragma once

#include <cstddef>
#include <map>
#include <string>
#include <vector>

#include "tsqc/alignment/TimestampAlignment.hpp"
#include "tsqc/io/DatasetLoader.hpp"

namespace tsqc::alignment {

enum class AlignmentGrid {
    Union,
    Intersection
};

struct GroupAlignmentReport {
    std::string alignment_group;
    std::size_t source_count{0};
    bool is_group_aligned{true};
    std::size_t common_timestamp_count{0};
    std::size_t union_timestamp_count{0};
    std::size_t missing_timestamp_count{0};
    std::map<std::string, std::size_t> per_source_point_count;
    double shared_grid_ratio{1.0};
};

struct MultiSourceAlignedSeries {
    io::MultiSourceSeries source;
    AlignmentResult alignment_result;
};

struct MultiSourceAlignmentOutput {
    std::vector<MultiSourceAlignedSeries> sources;
    GroupAlignmentReport before;
    GroupAlignmentReport after;
};

class MultiSourceAlignmentDetector {
public:
    GroupAlignmentReport detect(const io::MultiSourceGroup& group) const;
};

class MultiSourceAligner {
public:
    MultiSourceAlignmentOutput align(
        const io::MultiSourceGroup& group,
        AlignmentStrategy strategy,
        AlignmentGrid grid,
        double max_alignment_gap = 0.0) const;

private:
    static std::vector<double> build_grid(const io::MultiSourceGroup& group, AlignmentGrid grid);
    static std::pair<core::TimePoint, double> interpolate_at(
        const std::vector<core::TimePoint>& points,
        double t,
        AlignmentStrategy strategy,
        double max_alignment_gap);
};

AlignmentGrid parse_alignment_grid(const std::string& value);
const char* to_string(AlignmentGrid grid) noexcept;

} // namespace tsqc::alignment
