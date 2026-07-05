#include <iostream>
#include <string>

#include "tsqc/benchmark/BenchmarkRunner.hpp"
#include "tsqc/config/CommandLineOptions.hpp"
#include "tsqc/io/ResultWriter.hpp"

int main(int argc, char** argv) {
    try {
        const tsqc::config::CommandLineOptions options;
        const auto config = options.parse(argc, argv);

        const tsqc::benchmark::BenchmarkRunner runner;
        const auto metrics = runner.run(config);

        const tsqc::io::ResultWriter writer;
        writer.write(config.out_file, metrics);

        std::cout << "Loaded series count: " << runner.loaded_series_count() << '\n';
        std::cout << "Processed series count: " << runner.processed_series_count() << '\n';
        std::cout << "Output file path: " << config.out_file.string() << '\n';
        std::cout << "Wrote " << metrics.size() << " result rows to " << config.out_file.string() << '\n';
        return 0;
    } catch (const std::exception& ex) {
        const std::string message = ex.what();
        if (message.rfind("Usage:", 0) == 0) {
            std::cout << message << '\n';
            return 0;
        }
        std::cerr << "Error: " << message << '\n';
        std::cerr << tsqc::config::CommandLineOptions::usage() << '\n';
        return 1;
    }
}
