#include "tsqc/config/CommandLineOptions.hpp"

#include "tsqc/alignment/TimestampAlignment.hpp"

#include <sstream>
#include <stdexcept>
#include <string>

namespace tsqc::config {

namespace {

std::vector<std::string> split_csv_names(const std::string& text) {
    std::vector<std::string> names;
    std::stringstream ss(text);
    std::string item;
    while (std::getline(ss, item, ',')) {
        if (!item.empty()) {
            names.push_back(item);
        }
    }
    return names;
}

} // namespace

ExperimentConfig CommandLineOptions::parse(int argc, char** argv) const {
    ExperimentConfig config;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        auto require_value = [&](const std::string& option) -> std::string {
            if (i + 1 >= argc) {
                throw std::runtime_error("Missing value for option: " + option);
            }
            return argv[++i];
        };

        if (arg == "--data") {
            config.data_dir = require_value(arg);
        } else if (arg == "--eps") {
            config.eps = std::stod(require_value(arg));
        } else if (arg == "--queries") {
            config.query_count = static_cast<std::size_t>(std::stoull(require_value(arg)));
        } else if (arg == "--out") {
            config.out_file = require_value(arg);
        } else if (arg == "--seed") {
            config.seed = static_cast<std::uint64_t>(std::stoull(require_value(arg)));
        } else if (arg == "--max-series") {
            config.max_series = static_cast<std::size_t>(std::stoull(require_value(arg)));
        } else if (arg == "--max-points-per-series") {
            config.max_points_per_series = static_cast<std::size_t>(std::stoull(require_value(arg)));
        } else if (arg == "--min-points-per-range") {
            config.min_points_per_range = static_cast<std::size_t>(std::stoull(require_value(arg)));
        } else if (arg == "--include-dataset") {
            config.include_datasets = split_csv_names(require_value(arg));
        } else if (arg == "--exclude-dataset") {
            config.exclude_datasets = split_csv_names(require_value(arg));
        } else if (arg == "--enable-cold-merge") {
            config.enable_cold_merge = true;
        } else if (arg == "--cold-eps") {
            config.cold_eps = std::stod(require_value(arg));
        } else if (arg == "--cold-l2-limit") {
            config.cold_l2_limit = std::stod(require_value(arg));
        } else if (arg == "--cold-gamma-limit") {
            config.cold_gamma_limit = std::stod(require_value(arg));
        } else if (arg == "--cold-min-segments") {
            config.cold_min_segments = static_cast<std::size_t>(std::stoull(require_value(arg)));
        } else if (arg == "--alignment-strategy") {
            config.alignment_strategy = alignment::parse_alignment_strategy(require_value(arg));
        } else if (arg == "--alignment-step") {
            const std::string value = require_value(arg);
            config.alignment_step = value == "auto" ? 0.0 : std::stod(value);
        } else if (arg == "--alignment-reference") {
            config.alignment_reference = alignment::parse_alignment_reference(require_value(arg));
        } else if (arg == "--max-alignment-gap") {
            config.max_alignment_gap = std::stod(require_value(arg));
        } else if (arg == "--allow-duplicate-timestamps") {
            config.allow_duplicate_timestamps = true;
        } else if (arg == "--timestamp-disorder-policy") {
            config.timestamp_disorder_policy = alignment::parse_timestamp_disorder_policy(require_value(arg));
        } else if (arg == "--enable-whole-sequence-matching") {
            config.enable_whole_sequence_matching = true;
        } else if (arg == "--topk") {
            config.topk = static_cast<std::size_t>(std::stoull(require_value(arg)));
        } else if (arg == "--multi-source") {
            config.multi_source = true;
        } else if (arg == "--alignment-mode") {
            config.alignment_mode = require_value(arg);
            if (config.alignment_mode != "series" && config.alignment_mode != "group") {
                throw std::runtime_error("Unknown alignment mode: " + config.alignment_mode);
            }
        } else if (arg == "--alignment-grid") {
            config.alignment_grid = require_value(arg);
            if (config.alignment_grid != "union" && config.alignment_grid != "intersection") {
                throw std::runtime_error("Unknown alignment grid: " + config.alignment_grid);
            }
        } else if (arg == "--help" || arg == "-h") {
            throw std::runtime_error(usage());
        } else {
            throw std::runtime_error("Unknown option: " + arg);
        }
    }

    return config;
}

const char* CommandLineOptions::usage() noexcept {
    return "Usage: ts_compress --data dataset_afterhandled --eps 0.01 --queries 1000 --out results.csv "
           "[--max-series N] [--max-points-per-series N] "
           "[--min-points-per-range N] "
           "[--include-dataset name1,name2] [--exclude-dataset name1,name2] [--seed N] "
           "[--enable-cold-merge] [--cold-eps N] [--cold-l2-limit N] "
           "[--cold-gamma-limit N] [--cold-min-segments N] "
           "[--alignment-strategy none|nearest|linear|plato] [--alignment-step N|auto] "
           "[--alignment-reference auto|global|per-series] [--max-alignment-gap N] "
           "[--allow-duplicate-timestamps] [--timestamp-disorder-policy reject|sort|skip] "
           "[--enable-whole-sequence-matching] [--topk N] "
           "[--multi-source] [--alignment-mode series|group] [--alignment-grid union|intersection]";
}

} // namespace tsqc::config
