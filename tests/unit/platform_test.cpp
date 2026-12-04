// The Win32 calls the Linux port stands in for (platform_linux.h). On Windows the same checks run against the real
// Win32, natively and under Wine, so they pin what the stand-ins must do.
#include "infinity_loader_common_types.h"
#include "unit.h"

#include <filesystem>
#include <fstream>
#include <string>

static int vsnprintfS(char* buffer, size_t size, const char* format, ...) {
	va_list args;
	va_start(args, format);
	const int written = _vsnprintf_s(buffer, size, _TRUNCATE, format, args);
	va_end(args);
	return written;
}

static void all() {
	char buffer[4];
	CHECK("vsnprintf_fits", vsnprintfS(buffer, sizeof(buffer), "%d", 123) == 3 && std::string(buffer) == "123");
	CHECK("vsnprintf_truncates", vsnprintfS(buffer, sizeof(buffer), "%d", 12345) == -1 && std::string(buffer) == "123");

	// An unaligned address in this test's own code, like setSegmentProtection on .text
	volatile unsigned char* code = reinterpret_cast<unsigned char*>(&all) + 1;
	DWORD oldProtection;
	CHECK("protect_rwx", VirtualProtect(const_cast<unsigned char*>(code), 1, PAGE_EXECUTE_READWRITE, &oldProtection) != 0);
	*code = *code; // faults unless the page is writable
	CHECK("protect_rx", VirtualProtect(const_cast<unsigned char*>(code), 1, PAGE_EXECUTE_READ, &oldProtection) != 0);

	TCHAR path[MAX_PATH];
	CHECK("module_file_name", GetModuleFileName(nullptr, path, MAX_PATH) > 0
		&& String{ path }.find(TEXT("unit_platform")) != String::npos);

	SYSTEM_INFO info;
	GetSystemInfo(&info);
	const DWORD granularity = info.dwAllocationGranularity;
	CHECK("allocation_granularity", granularity >= 4096 && (granularity & (granularity - 1)) == 0);

	// As unzipCurrentFile writes an extracted file
	const String file = TEXT("unit_platform.tmp");
	const HANDLE handle = CreateFile(file.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
	DWORD written = 0;
	CHECK("create_write_close", handle != INVALID_HANDLE_VALUE && WriteFile(handle, "abc", 3, &written, nullptr)
		&& written == 3 && CloseHandle(handle));
	std::string content;
	std::ifstream(std::filesystem::path{ file }) >> content;
	CHECK("written_content", content == "abc");
	std::filesystem::remove(file);
}

UNIT_MAIN(all)
