// A unit test is an exe that prints `PASS <check>` / `FAIL <check>: <where>` lines, which run_e2e.py collects
// into its table, and exits with the number of failures.
#pragma once
#include <cstdio>

inline int g_failures = 0;

#define CHECK(name, cond) \
	((cond) ? std::printf("PASS %s\n", name) \
	        : (++g_failures, std::printf("FAIL %s: %s (%s:%d)\n", name, #cond, __FILE__, __LINE__)))

#define UNIT_MAIN(body) \
	int main() { body(); std::fflush(stdout); return g_failures; }
