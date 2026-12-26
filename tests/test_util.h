#pragma once
// Minimal assertion helpers shared by the tests (no external framework,
// so the tests build with nothing but a C++17 compiler).

#include <cmath>
#include <cstdio>
#include <ostream>
#include <sstream>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

namespace unit {

inline int& checkCount() {
    static int count = 0;
    return count;
}

inline int& failureCount() {
    static int count = 0;
    return count;
}

namespace detail {

template <typename T, typename = void>
struct IsStreamable : std::false_type {};

template <typename T>
struct IsStreamable<T, std::void_t<decltype(std::declval<std::ostream&>() << std::declval<const T&>())>>
    : std::true_type {};

} // namespace detail

/// Human readable rendering of a value for failure messages.
template <typename T>
std::string toText(const T& value) {
    if constexpr (std::is_arithmetic<T>::value) {
        return std::to_string(value);
    } else if constexpr (std::is_enum<T>::value) {
        return std::to_string(static_cast<long long>(value));
    } else if constexpr (std::is_convertible<const T&, std::string_view>::value) {
        return std::string(std::string_view(value));
    } else if constexpr (detail::IsStreamable<T>::value) {
        std::ostringstream stream;
        stream << value;
        return stream.str();
    } else {
        return "<value>";
    }
}

inline void report(bool passed, const char* expression, const char* file, int line, const std::string& extra = {}) {
    ++checkCount();
    if (passed) return;
    ++failureCount();
    std::printf("FAIL %s:%d\n      %s%s\n", file, line, expression, extra.empty() ? "" : ("\n      " + extra).c_str());
}

template <typename A, typename B>
void checkEqual(A actual, B expected, const char* expression, const char* file, int line) {
    report(actual == expected, expression, file, line,
           "actual: " + toText(actual) + "  expected: " + toText(expected));
}

inline void checkNear(double actual, double expected, double tolerance, const char* expression, const char* file, int line) {
    report(std::fabs(actual - expected) <= tolerance, expression, file, line,
           "actual: " + std::to_string(actual) + "  expected: " + std::to_string(expected));
}

inline int summary(const char* name) {
    if (failureCount() == 0) {
        std::printf("[PASS] %s (%d checks)\n", name, checkCount());
        return 0;
    }
    std::printf("[FAIL] %s (%d of %d checks failed)\n", name, failureCount(), checkCount());
    return 1;
}

} // namespace unit

// CHECK is variadic so expressions containing brace-initializers with commas
// (e.g. `CHECK(a == uni::Color{ 1, 2, 3, 4 })`) work without extra parens.
#define CHECK(...) unit::report((__VA_ARGS__), #__VA_ARGS__, __FILE__, __LINE__)
#define CHECK_MSG(expr, msg) unit::report((expr), #expr, __FILE__, __LINE__, (msg))
#define CHECK_EQ(a, b) unit::checkEqual((a), (b), #a " == " #b, __FILE__, __LINE__)
#define CHECK_NEAR(a, b, eps) unit::checkNear((a), (b), (eps), #a " ~= " #b, __FILE__, __LINE__)
