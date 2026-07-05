#pragma once

#include <cstddef>
#include <string>
#include <unordered_map>

namespace tsqc::query_workload {

enum class QueryKind {
    Point,
    RangeSum,
    RangeAvg
};

struct QueryWorkloadMix {
    double point_ratio{0.4};
    double range_sum_ratio{0.4};
    double range_avg_ratio{0.2};
};

class QueryFrequencyMonitor {
public:
    void record(const std::string& series_id, QueryKind kind, std::size_t count = 1) {
        frequencies_[series_id] += count;
        kind_counts_[static_cast<std::size_t>(kind)] += count;
    }

    std::size_t frequency(const std::string& series_id) const noexcept {
        const auto it = frequencies_.find(series_id);
        return it == frequencies_.end() ? 0U : it->second;
    }

    std::size_t count(QueryKind kind) const noexcept {
        return kind_counts_[static_cast<std::size_t>(kind)];
    }

    QueryWorkloadMix default_mix() const noexcept {
        return {};
    }

private:
    std::unordered_map<std::string, std::size_t> frequencies_;
    std::size_t kind_counts_[3]{0, 0, 0};
};

} // namespace tsqc::query_workload
