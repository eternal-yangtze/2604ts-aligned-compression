#pragma once

#include <exception>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace tsqc_test {

using TestFn = void (*)();

struct TestCase {
    std::string name;
    TestFn fn;
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}

struct Registrar {
    Registrar(const char* name, TestFn fn) {
        registry().push_back({name, fn});
    }
};

inline int run_all() {
    int failed = 0;
    for (const auto& test : registry()) {
        try {
            test.fn();
            std::cout << "[pass] " << test.name << '\n';
        } catch (const std::exception& ex) {
            ++failed;
            std::cerr << "[fail] " << test.name << ": " << ex.what() << '\n';
        } catch (...) {
            ++failed;
            std::cerr << "[fail] " << test.name << ": unknown exception\n";
        }
    }
    return failed == 0 ? 0 : 1;
}

} // namespace tsqc_test

#define TSQC_TEST_CONCAT_IMPL(a, b) a##b
#define TSQC_TEST_CONCAT(a, b) TSQC_TEST_CONCAT_IMPL(a, b)
#define TEST_CASE(name) TSQC_TEST_CASE_IMPL(name, __COUNTER__)
#define TSQC_TEST_CASE_IMPL(name, counter) \
    static void TSQC_TEST_CONCAT(tsqc_test_fn_, counter)(); \
    static tsqc_test::Registrar TSQC_TEST_CONCAT(tsqc_test_reg_, counter)(name, TSQC_TEST_CONCAT(tsqc_test_fn_, counter)); \
    static void TSQC_TEST_CONCAT(tsqc_test_fn_, counter)()

#define REQUIRE(expr) \
    do { \
        if (!(expr)) { \
            throw std::runtime_error(std::string("Requirement failed: ") + #expr); \
        } \
    } while (false)
