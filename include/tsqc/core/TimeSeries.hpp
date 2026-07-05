#pragma once

#include <string>
#include <vector>

#include "tsqc/core/TimePoint.hpp"

namespace tsqc::core {

class TimeSeries {
public:
    TimeSeries() = default;
    TimeSeries(std::string dataset_name, std::string series_id);

    const std::string& dataset_name() const noexcept;
    const std::string& series_id() const noexcept;
    const std::vector<TimePoint>& points() const noexcept;
    std::vector<TimePoint>& points() noexcept;

    void add_point(const TimePoint& point);
    bool empty() const noexcept;
    std::size_t size() const noexcept;
    double start_time() const;
    double end_time() const;

private:
    std::string dataset_name_;
    std::string series_id_;
    std::vector<TimePoint> points_;
};

} // namespace tsqc::core
