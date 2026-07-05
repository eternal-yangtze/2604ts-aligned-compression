add_executable(tsqc_tests
    test_main.cpp
    test_timestamp_alignment_detector.cpp
    test_timestamp_aligner.cpp
    test_alignment_query_bounds.cpp
    test_whole_sequence_matcher.cpp
    test_multisource.cpp
    test_multisource_validation.cpp
    config/test_command_line_options.cpp
    core/test_core.cpp
    io/test_io.cpp
    compression/test_compression.cpp
    compression/test_cold_segment_merger.cpp
    compression/test_hot_learned.cpp
    compression/test_function_fitter.cpp
    compression/test_random_access.cpp
    compression/test_hybrid_system.cpp
    compression/test_adaptive_policy.cpp
    index/test_index.cpp
    query/test_query.cpp
    query/test_plato_error_engine.cpp
    query/test_plato_matching.cpp
    query/test_alignment_plato.cpp
    benchmark/test_benchmark.cpp
    benchmark/test_end_to_end.cpp
)

target_link_libraries(tsqc_tests PRIVATE tsqc_core)
target_include_directories(tsqc_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

set(TSQC_TEST_NAMES
    tsqc_tests
    alignment_detector_regular
    alignment_detector_missing
    timestamp_aligner_nearest
    timestamp_aligner_linear
    timestamp_aligner_plato
    alignment_query_bounds
    cli_options
    core_timeseries
    csv_io
    pla_compression
    cold_merge
    segment_index
    compressed_query
    benchmark_metrics
    end_to_end
    whole_sequence_matching
    error_bound_pipeline
    result_writer
    summarize_results_py_slot
    hot_learned
    function_fitter
    learned_random_access
    learned_model_distribution
    hot_cold_policy
    plato_residual_metrics
    plato_point_query
    plato_range_sum
    plato_range_avg
    plato_matching_bound
    hybrid_hot_cold_switching
    baseline_comparisons
    alignment_plato
    unified_compression_metrics
    query_workload_mix
    adaptive_policy_decision
    adaptive_policy_volatility
    adaptive_weight_ewma
    adaptive_policy_regression
    multisource_loader
    multisource_detector
    multisource_aligner
    multisource_end_to_end
    multisource_validation_aligned
    multisource_validation_unaligned_clean
    multisource_validation_union_grid
    multisource_validation_legacy_csv
)

foreach(test_name IN LISTS TSQC_TEST_NAMES)
    add_test(NAME ${test_name} COMMAND tsqc_tests)
endforeach()

find_package(Python3 COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
    add_test(NAME summarize_results_py COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_summarize_results.py)
endif()
