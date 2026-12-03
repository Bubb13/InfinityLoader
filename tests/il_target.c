// Stand-in for the game exe in tests/run_e2e.py. The loader only pattern-scans .text, so the markers live
// there; scenarios resolve their fields through pattern `Operations` and compare with target.txt.
#define WIN32_LEAN_AND_MEAN
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#define U(p) ((unsigned long long)(uintptr_t)(p))

#pragma section(".text", read, execute)
// Offsets are part of the scenarios' Operations: magic 0, m 16, f 24, neg8 32, neg16 34, disp 36,
// write_slot 40, bytes_slot 44. The first 32 bytes are _base/il_target.ini's Hardcoded_malloc/free.
__declspec(allocate(".text")) const struct {
	char magic[16];
	void* (*m)(size_t);
	void (*f)(void*);
	int8_t neg8;
	int16_t neg16;
	int32_t disp;        // RIP-relative style: end of this field + disp = magic
	uint32_t write_slot; // pattern-ops WRITEs here
	uint8_t bytes_slot[4];
} il_marker = { "IL-E2E-MARKER-1", malloc, free, -2, -300, -40, 7, { 1, 2, 3, 4 } };

// pattern-list: three hits in .text, and one copy outside it that a .text-only scan must not report.
__declspec(allocate(".text")) const struct { char magic[16]; uint64_t index; }
	il_list[3] = { { "IL-E2E-LIST-1", 1 }, { "IL-E2E-LIST-1", 2 }, { "IL-E2E-LIST-1", 3 } };
static const char il_list_rdata[16] = "IL-E2E-LIST-1";

int main(int argc, char* argv[]) {
	// Written after the loader resumed us, so it also proves the process ran on normally.
	FILE* out = fopen("target.txt", "w");
	if (!out) return 1;
	// `key value` lines: run_e2e.py compares them with the scripts' EXPECT lines and the INI cache.
	fprintf(out, "il_marker %llu\nmalloc %llu\nfree %llu\nimage_base %llu\n",
		U(&il_marker), U(malloc), U(free), U(GetModuleHandleA(NULL)));
	// il_marker is const: read the slots through volatile, or /O2 prints their initializers.
	const volatile uint8_t* bytes = il_marker.bytes_slot;
	fprintf(out, "write_slot %u\nbytes_slot %02x%02x%02x%02x\n",
		*(const volatile uint32_t*)&il_marker.write_slot, bytes[0], bytes[1], bytes[2], bytes[3]);
	for (int i = 0; i < 3; ++i) fprintf(out, "list%d %llu\n", i + 1, U(&il_list[i]));
	fprintf(out, "list_rdata %llu\n", U(il_list_rdata));
	for (int i = 1; i < argc; ++i) fprintf(out, "arg%d %s\n", i, argv[i]);
	if (fclose(out)) return 1;

	if (argc > 1 && strcmp(argv[1], "crash") == 0) {
		*(volatile int*)0 = 0; // the crash scenario
	}
	return 0;
}
