#include "tsqc/core/TimeSeries.hpp"

#include <stdexcept>
#include <utility>

namespace tsqc::core {

TimeSeries::TimeSeries(std::string dataset_name, std::string series_id)
    : dataset_name_(std::move(dataset_name)), series_id_(std::move(series_id)) {}

const std::string& TimeSeries::dataset_name() const noexcept {
    return dataset_name_;
}

const std::string& TimeSeries::series_id() const noexcept {
    return series_id_;
}

const std::vector<TimePoint>& TimeSeries::points() const noexcept {
    return points_;
}

std::vector<TimePoint>& TimeSeries::points() noexcept {
    return points_;
}

void TimeSeries::add_point(const TimePoint& point) {
    points_.push_back(point);
}

bool TimeSeries::empty() const noexcept {
    return points_.empty();
}

std::size_t TimeSeries::size() const noexcept {
    return points_.size();
}

double TimeSeries::start_time() const {
    if (points_.empty()) {
        throw std::runtime_error("TimeSeries has no start time because it is empty");
    }
    return points_.front().t;
}

double TimeSeries::end_time() const {
    if (points_.empty()) {
        throw std::runtime_error("TimeSeries has no end time because it is empty");
    }
    return points_.back().t;
}

} // namespace tsqc::core
