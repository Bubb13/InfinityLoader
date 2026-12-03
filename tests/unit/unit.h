// A unit test is an exe that prints `PASS <check>` / `FAIL <check>: <where>` lines, which run_e2e.py collects
// into its table, and exits with the number of failures.
#pragma once
#include <cstdio>
#include <string>

inline int g_failures = 0;

// fputs: infinity_loader_common_types.h #defines printf and fprintf away.
inline void unitLine(const std::string& line) {
	std::fputs((line + "\n").c_str(), stdout);
}

#define CHECK(name, cond) \
	((cond) ? unitLine(std::string("PASS ") + name) \
	        : (++g_failures, unitLine(std::string("FAIL ") + name + ": " + #cond + " (" + __FILE__ + ":" + std::to_string(__LINE__) + ")")))

#define UNIT_MAIN(body) \
	int main() { body(); std::fflush(stdout); return g_failures; }
