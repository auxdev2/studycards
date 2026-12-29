#include "test.h"

#include <exception>
#include <iostream>

namespace studycards {
namespace test {

std::vector<TestCase>& registry() {
    static std::vector<TestCase> cases;
    return cases;
}

int& failure_count() {
    static int count = 0;
    return count;
}

int& check_count() {
    static int count = 0;
    return count;
}

void report_failure(const char* file, int line, const std::string& message) {
    ++failure_count();
    std::cerr << "    FAIL " << file << ":" << line << ": " << message << "\n";
}

}  // namespace test
}  // namespace studycards

int main() {
    using namespace studycards::test;
    int failed_tests = 0;
    for (const TestCase& test_case : registry()) {
        const int before = failure_count();
        std::cout << "[ RUN      ] " << test_case.name << "\n";
        try {
            test_case.fn();
        } catch (const std::exception& error) {
            report_failure(test_case.name, 0, std::string("unexpected exception: ") + error.what());
        } catch (...) {
            report_failure(test_case.name, 0, "unexpected exception");
        }
        if (failure_count() == before) {
            std::cout << "[       OK ] " << test_case.name << "\n";
        } else {
            ++failed_tests;
            std::cout << "[  FAILED  ] " << test_case.name << "\n";
        }
    }
    std::cout << "\n" << registry().size() << " tests, " << check_count() << " checks, " << failed_tests
              << " failed\n";
    if (failed_tests == 0) {
        std::cout << "ALL TESTS PASSED\n";
        return 0;
    }
    std::cout << "TESTS FAILED\n";
    return 1;
}
