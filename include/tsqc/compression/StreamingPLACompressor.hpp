#pragma once

#include <string>
#include <vector>

#include "tsqc/compression/ErrorTracker.hpp"
#include "tsqc/compression/ICompressor.hpp"
#include "tsqc/compression/LeastSquaresFitter.hpp"

namespace tsqc::compression {

/* 在线 PLA 压缩器。新点加入当前 buffer 后若最大绝对误差不超过 eps，则继续扩展；
   否则关闭当前段，并用上一点和当前点启动新段。 */
class StreamingPLACompressor : public ICompressor {
public:
    explicit StreamingPLACompressor(double eps);

    void reset(std::string dataset_name, std::string series_id) override;
    void append(const core::TimePoint& point) override;
    std::vector<core::Segment> finish() override;

    double eps() const noexcept;

private:
    core::Segment make_segment(const std::vector<core::TimePoint>& points) const;

    double eps_{0.0};
    std::string dataset_name_;
    std::string series_id_;
    std::vector<core::TimePoint> buffer_;
    std::vector<core::Segment> segments_;
    bool has_last_t_{false};
    double last_t_{0.0};
    LeastSquaresFitter fitter_;
    ErrorTracker error_tracker_;
};

} // namespace tsqc::compression
