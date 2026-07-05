#include "tsqc/compression/HybridCompressionSystem.hpp"

#include <algorithm>
#include <cmath>

#include "tsqc/compression/ColdSegmentMerger.hpp"
#include "tsqc/compression/HotLearnedCompressor.hpp"
#include "tsqc/compression/StreamingPLACompressor.hpp"

namespace tsqc::compression {

namespace {

constexpr std::size_t kRawPointBits = 2U * sizeof(double) * 8U;
constexpr std::size_t kLinearSegmentBits = 2U * 64U + 2U * 64U + 32U;

double reconstruction_mae(const core::TimeSeries& series, const std::vector<core::Segment>& segments) {
    if (series.empty()) {
        return 0.0;
    }
    double error = 0.0;
    for (const auto& point : series.points()) {
        const auto it = std::find_if(segments.begin(), segments.end(), [&](const auto& segment) {
            return segment.contains(point.t);
        });
        if (it != segments.end()) {
            error += std::abs(it->eval(point.t) - point.value);
        }
    }
    return error / static_cast<double>(series.size());
}

} // namespace

double UnifiedCompressedSeries::logical_compression_ratio() const noexcept {
    const double raw_bits = static_cast<double>(original_point_count * kRawPointBits);
    return raw_bits <= 0.0 ? 0.0 : static_cast<double>(estimated_bits) / raw_bits;
}

double UnifiedCompressedSeries::physical_compression_ratio() const noexcept {
    const double raw_bytes = static_cast<double>(original_point_count * sizeof(core::TimePoint));
    const double compressed_bytes = static_cast<double>(segments.size() * sizeof(core::Segment));
    return raw_bytes <= 0.0 ? 0.0 : compressed_bytes / raw_bytes;
}

double UnifiedCompressedSeries::bits_per_point() const noexcept {
    return original_point_count == 0
               ? 0.0
               : static_cast<double>(estimated_bits) / static_cast<double>(original_point_count);
}

double UnifiedCompressedSeries::segment_density() const noexcept {
    return original_point_count == 0
               ? 0.0
               : static_cast<double>(segments.size()) / static_cast<double>(original_point_count);
}

UnifiedCompressedSeries HybridCompressionSystem::compress(
    const core::TimeSeries& series,
    std::size_t query_frequency,
    const HybridCompressionConfig& config) const {
    UnifiedCompressedSeries result;
    result.original_point_count = series.size();
    HotColdPolicy policy;
    policy.threshold = config.hot_frequency_threshold;
    if (policy.is_hot(query_frequency)) {
        result.tier = CompressionTier::HotLearned;
        HotLearnedCompressor compressor(config.hot_eps, config.hot_alpha, config.hot_beta);
        compressor.reset(series.dataset_name(), series.series_id());
        for (const auto& point : series.points()) {
            compressor.append(point);
        }
        const auto learned = compressor.finish_learned();
        result.estimated_bits = 0;
        for (const auto& segment : learned) {
            result.estimated_bits += segment.estimated_bits;
        }
        result.segments = compressor.finish();
        StreamingPLACompressor pla(config.hot_eps);
        pla.reset(series.dataset_name(), series.series_id());
        for (const auto& point : series.points()) {
            pla.append(point);
        }
        const auto pla_segments = pla.finish();
        if (reconstruction_mae(series, result.segments) > reconstruction_mae(series, pla_segments) + 1e-12) {
            result.segments = pla_segments;
            result.estimated_bits = result.segments.size() * kLinearSegmentBits;
        }
        return result;
    }

    result.tier = CompressionTier::ColdPLA;
    StreamingPLACompressor compressor(config.cold_eps);
    compressor.reset(series.dataset_name(), series.series_id());
    for (const auto& point : series.points()) {
        compressor.append(point);
    }
    auto segments = compressor.finish();
    if (config.enable_cold_merge) {
        CompressionConfig cold_config;
        cold_config.eps = config.cold_eps;
        cold_config.cold_eps = config.cold_eps;
        cold_config.enable_cold_merge = true;
        ColdSegmentMerger merger;
        segments = merger.merge(segments, cold_config);
    }
    result.estimated_bits = segments.size() * kLinearSegmentBits;
    result.segments = std::move(segments);
    return result;
}

} // namespace tsqc::compression
