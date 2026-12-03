// Stand-in for the game exe in tests/run_e2e.py. The loader only pattern-scans .text, so the
// marker lives there; its pointers let the fixture resolve Hardcoded_malloc/free via `ADD n, READ QWORD`.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#pragma section(".text", read, execute)
__declspec(allocate(".text")) const struct { char magic[16]; void* (*m)(size_t); void (*f)(void*); }
	il_marker = { "IL-E2E-MARKER-1", malloc, free };

int main(void) {
	// Written after the loader resumed us, so it also proves the process ran on normally.
	FILE* out = fopen("target.txt", "w");
	if (!out) return 1;
	// run_e2e.py checks the Hardcoded_malloc/free the loader resolved against the last two lines.
	fprintf(out, "%llu\n%llu\n%llu\n", (unsigned long long)(uintptr_t)&il_marker,
		(unsigned long long)(uintptr_t)malloc, (unsigned long long)(uintptr_t)free);
	return fclose(out) != 0;
}
