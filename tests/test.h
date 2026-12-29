#pragma once

#include <cmath>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

namespace studycards {
namespace test {

struct TestCase {
    const char* name;
    void (*fn)();
};

std::vector<TestCase>& registry();
int& failure_count();
int& check_count();
void report_failure(const char* file, int line, const std::string& message);

inline std::string to_string(const std::string& value) { return "\"" + value + "\""; }
inline std::string to_string(const char* value) { return std::string("\"") + value + "\""; }
inline std::string to_string(bool value) { return value ? "true" : "false"; }

template <typename T>
std::string to_string(const T& value) {
    std::ostringstream out;
    out << value;
    return out.str();
}

inline std::string to_string(double value) {
    std::ostringstream out;
    out << std::setprecision(12) << value;
    return out.str();
}

}  // namespace test
}  // namespace studycards

#define SC_TEST(name)                                                                    \
    static void name();                                                                  \
    static const bool name##_registered =                                                \
        (::studycards::test::registry().push_back({#name, &name}), true);                \
    static void name()

#define SC_CHECK(condition)                                                              \
    do {                                                                                 \
        ++::studycards::test::check_count();                                             \
        if (!(condition)) {                                                              \
            ::studycards::test::report_failure(__FILE__, __LINE__, "expected: " #condition); \
        }                                                                                \
    } while (0)

#define SC_CHECK_EQ(actual, expected)                                                    \
    do {                                                                                 \
        ++::studycards::test::check_count();                                             \
        const auto actual_value = (actual);                                              \
        const auto expected_value = (expected);                                          \
        if (!(actual_value == expected_value)) {                                         \
            ::studycards::test::report_failure(                                          \
                __FILE__, __LINE__,                                                      \
                std::string("expected ") + #actual + " == " + #expected + ", got " +     \
                    ::studycards::test::to_string(actual_value) + " vs " +               \
                    ::studycards::test::to_string(expected_value));                      \
        }                                                                                \
    } while (0)

#define SC_CHECK_NEAR(actual, expected, tolerance)                                       \
    do {                                                                                 \
        ++::studycards::test::check_count();                                             \
        const double actual_value = (actual);                                            \
        const double expected_value = (expected);                                        \
        if (std::fabs(actual_value - expected_value) > (tolerance)) {                     \
            ::studycards::test::report_failure(                                          \
                __FILE__, __LINE__,                                                      \
                std::string("expected ") + #actual + " near " + #expected + ", got " +   \
                    ::studycards::test::to_string(actual_value) + " vs " +               \
                    ::studycards::test::to_string(expected_value));                      \
        }                                                                                \
    } while (0)
