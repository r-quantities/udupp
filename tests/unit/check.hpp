/// Checks for the tests, which are written as
///
///     TEST("Title") {
///         CHECK_EQ(u("N m").base().str(), "kg m^2/s^2");
///     }
///
/// Each file is a test of CTest, with the name of the file.
#pragma once

#include <udu/udu.hpp>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>

namespace test {

/// Counts a check, and reports it if it fails. Returns `ok`.
bool check(bool ok, const char* file, int line, const std::string& what);

template <class A, class B>
void check_eq(const A& a, const B& b, const char* file, int line,
              const char* what) {
    if (!check(a == b, file, line, what))
        std::cerr << "    got '" << a << "', expected '" << b << "'\n";
}

/// Adds a test to those that main() runs.
struct Register {
    Register(const char* file, const char* title, void (*run)());
};

/// A system with the built-in database, which tests must not change.
const udu::System& shared();

/// A unit of the shared system.
udu::Unit u(const std::string& text);

const char* name(udu::Errc);

/// "ok" or the name of the error.
template <class T>
std::string outcome(const udu::Result<T>& r) {
    return r ? "ok" : name(r.error().code);
}

inline bool close(double a, double b, double tolerance = 1e-12) {
    return std::fabs(a - b) <= tolerance * std::max(std::fabs(a), std::fabs(b));
}

}  // namespace test

#define CHECK(x) test::check((x), __FILE__, __LINE__, #x)
#define CHECK_EQ(a, b) test::check_eq((a), (b), __FILE__, __LINE__, #a)

#define TEST_JOIN(a, b) a##b
#define TEST_NAME(a, b) TEST_JOIN(a, b)
#define TEST(title)                                             \
    static void TEST_NAME(test_, __LINE__)();                   \
    static const test::Register TEST_NAME(register_, __LINE__)( \
        __FILE__, title, TEST_NAME(test_, __LINE__));           \
    static void TEST_NAME(test_, __LINE__)()
