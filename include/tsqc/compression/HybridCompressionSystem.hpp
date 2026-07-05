#pragma once

#include <cstddef>
#include <vector>

#include "tsqc/core/Segment.hpp"
#include "tsqc/core/TimeSeries.hpp"

namespace tsqc::compression {

enum class CompressionTier {
    HotLearned,
    ColdPLA
};

struct HybridCompressionConfig {
    double hot_eps{0.01};
    double cold_eps{0.02};
    std::size_t hot_frequency_threshold{10};
    double hot_alpha{0.7};
    double hot_beta{0.3};
    bool enable_cold_merge{true};
};

struct UnifiedCompressedSeries {
    CompressionTier tier{CompressionTier::ColdPLA};
    std::vector<core::Segment> segments;
    std::size_t original_point_count{0};
    std::size_t estimated_bits{0};

    double logical_compression_ratio() const noexcept;
    double physical_compression_ratio() const noexcept;
    double bits_per_point() const noexcept;
    double segment_density() const noexcept;
};

class HybridCompressionSystem {
public:
    UnifiedCompressedSeries compress(
        const core::TimeSeries& series,
        std::size_t query_frequency,
        const HybridCompressionConfig& config) const;
};

} // namespace tsqc::compression
