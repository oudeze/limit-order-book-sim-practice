// Minimal doctest-like header for tests
// Single-header test framework

#ifndef DOCTEST_H
#define DOCTEST_H

#include <iostream>
#include <string>
#include <exception>
#include <cassert>
#include <vector>
#include <cstdlib>

#ifndef DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN 1
#endif

#define CHECK(expr) do { \
    if (!(expr)) { \
        std::cerr << "CHECK failed at " << __FILE__ << ":" << __LINE__ << ": " << #expr << "\n"; \
        std::abort(); \
    } \
} while(0)

#define CHECK_EQ(a, b) CHECK((a) == (b))
#define CHECK_NE(a, b) CHECK((a) != (b))
#define CHECK_LT(a, b) CHECK((a) < (b))
#define CHECK_GT(a, b) CHECK((a) > (b))
#define CHECK_LE(a, b) CHECK((a) <= (b))
#define CHECK_GE(a, b) CHECK((a) >= (b))

#define TEST_CASE_IMPL(name, line) \
    static void test_func_##line(); \
    struct test_wrapper_##line { \
        test_wrapper_##line() { \
            tests().push_back({name, test_func_##line}); \
        } \
    } test_instance_##line; \
    static void test_func_##line()

#define TEST_CASE(name) TEST_CASE_IMPL(name, __LINE__)

struct TestCase {
    const char* name;
    void (*func)();
};

inline std::vector<TestCase>& tests() {
    static std::vector<TestCase> t;
    return t;
}

#if DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
int main() {
    int passed = 0;
    int failed = 0;
    
    for (auto& test : tests()) {
        try {
            std::cout << "Running test: " << test.name << "... ";
            test.func();
            std::cout << "PASS\n";
            passed++;
        } catch (...) {
            std::cout << "FAIL\n";
            failed++;
        }
    }
    
    std::cout << "\nTests: " << passed << " passed, " << failed << " failed\n";
    return failed > 0 ? 1 : 0;
}
#endif

#endif // DOCTEST_H

