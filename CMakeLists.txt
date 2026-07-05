cmake_minimum_required(VERSION 3.20)

project(tsqc
    VERSION 0.1.0
    DESCRIPTION "Streaming time-series compression and compressed-query research prototype"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(TSQC_BUILD_TESTS "Build tsqc unit tests" ON)

add_library(tsqc_core
    src/alignment/TimestampAlignment.cpp
    src/alignment/TimestampAlignmentDetector.cpp
    src/alignment/TimestampAligner.cpp
    src/alignment/MultiSourceAlignment.cpp
    src/core/Metrics.cpp
    src/core/QueryRange.cpp
    src/core/Segment.cpp
    src/core/TimePoint.cpp
    src/core/TimeSeries.cpp
    src/io/CsvReader.cpp
    src/io/DatasetLoader.cpp
    src/io/ResultWriter.cpp
    src/matching/WholeSequenceMatcher.cpp
    src/compression/ErrorTracker.cpp
    src/compression/LeastSquaresFitter.cpp
    src/compression/StreamingPLACompressor.cpp
    src/compression/ColdSegmentMerger.cpp
    src/compression/HotLearnedCompressor.cpp
    src/compression/HybridCompressionSystem.cpp
    src/compression/AdaptiveCompressionPolicy.cpp
    src/index/SegmentIndex.cpp
    src/query/CompressedQueryEngine.cpp
    src/query/PlatoQueryErrorEngine.cpp
    src/query/TruthQueryEngine.cpp
    src/benchmark/BenchmarkRunner.cpp
    src/benchmark/MetricsCollector.cpp
    src/benchmark/QueryGenerator.cpp
    src/config/CommandLineOptions.cpp
    src/config/ExperimentConfig.cpp
)

target_include_directories(tsqc_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(tsqc_core PUBLIC cxx_std_17)

if(MSVC)
    target_compile_options(tsqc_core PRIVATE /W4 /utf-8)
else()
    target_compile_options(tsqc_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(ts_compress src/main.cpp)
target_link_libraries(ts_compress PRIVATE tsqc_core)

if(TSQC_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
