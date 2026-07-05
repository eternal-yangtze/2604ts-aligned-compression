#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "tsqc/compression/ICompressor.hpp"
#include "tsqc/core/Segment.hpp"
#include "tsqc/core/TimePoint.hpp"

namespace tsqc::compression {

enum class LearnedFunctionKind {
    Linear,
    Quadratic,
    Exponential,
    Radical
};

struct LearnedSegment {
    LearnedFunctionKind kind{LearnedFunctionKind::Linear};
    std::vector<double> params;
    double max_abs_error{0.0};
    double residual_l2{0.0};
    double residual_sum{0.0};
    double residual_energy{0.0};
    double residual_dot_f{0.0};
    double function_l2{0.0};
    double orthogonality_ratio{0.0};
    double epsilon_cancellation_ratio{0.0};
    double mean_abs_error{0.0};
    std::size_t point_count{0};
    std::size_t estimated_bits{0};
    double start_t{0.0};
    double end_t{0.0};
    double sum_y{0.0};
    double min_y{0.0};
    double max_y{0.0};
};

struct HotColdPolicy {
    std::size_t threshold{1};

    bool is_hot(std::size_t query_frequency) const noexcept;
};

class HotLearnedCompressor : public ICompressor {
public:
    explicit HotLearnedCompressor(double hot_eps, double alpha = 0.7, double beta = 0.3);

    void reset(std::string dataset_name, std::string series_id) override;
    void append(const core::TimePoint& point) override;
    std::vector<core::Segment> finish() override;

    std::vector<LearnedSegment> finish_learned();
    double point_query(double t) const;
    double evaluate(const LearnedSegment& segment, double t) const;
    double hot_eps() const noexcept;
    double alpha() const noexcept;
    double beta() const noexcept;
    const std::vector<LearnedSegment>& learned_segments() const noexcept;

    static const char* kind_name(LearnedFunctionKind kind) noexcept;

private:
    LearnedSegment make_segment(const std::vector<core::TimePoint>& points) const;
    LearnedSegment fit_best(const std::vector<core::TimePoint>& points) const;
    core::Segment to_linear_segment(const LearnedSegment& learned) const;
    const LearnedSegment* locate(double t) const;

    double hot_eps_{0.0};
    double alpha_{0.7};
    double beta_{0.3};
    std::string dataset_name_;
    std::string series_id_;
    std::vector<core::TimePoint> buffer_;
    std::vector<LearnedSegment> segments_;
    bool has_last_t_{false};
    double last_t_{0.0};
    bool finished_{false};
};

} // namespace tsqc::compression
