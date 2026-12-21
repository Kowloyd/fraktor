// FRAKTOR — (c) fiftONE3 — TestFramework.h
// Minimal self-contained test harness (no external dependency).
#pragma once

#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace ftest
{
struct Case { std::string name; std::function<void()> fn; };
inline std::vector<Case>& registry() { static std::vector<Case> r; return r; }
inline int& failures() { static int f = 0; return f; }
struct Reg { Reg(const char* n, std::function<void()> f) { registry().push_back({ n, std::move(f) }); } };

inline void check(bool ok, const char* expr, const char* file, int line)
{
    if (! ok) { ++failures(); std::printf("    FAILED: %s  (%s:%d)\n", expr, file, line); }
}
} // namespace ftest

#define FT_CAT2(a, b) a##b
#define FT_CAT(a, b) FT_CAT2(a, b)
#define TEST(name) static void name(); static ftest::Reg FT_CAT(reg_, name)(#name, name); static void name()
#define CHECK(x) ftest::check((x), #x, __FILE__, __LINE__)
#define CHECK_NEAR(a, b, tol) ftest::check(std::fabs(static_cast<double>(a) - static_cast<double>(b)) <= (tol), #a " ~= " #b, __FILE__, __LINE__)
