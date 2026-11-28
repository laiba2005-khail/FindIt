// TestHarness.h - tiny assertion helpers (no external framework needed).
#pragma once
#include <iostream>
static int g_pass = 0, g_fail = 0;
#define CHECK(cond) do { if (cond) ++g_pass; else { ++g_fail; std::cout << "  FAIL " << __FILE__ << ":" << __LINE__ << "  " << #cond << "\n"; } } while (0)
#define SECTION(name) std::cout << "[" << name << "]\n"
inline int testSummary(const char* suite) {
    std::cout << suite << ": " << g_pass << " passed, " << g_fail << " failed\n";
    return g_fail == 0 ? 0 : 1;
}
