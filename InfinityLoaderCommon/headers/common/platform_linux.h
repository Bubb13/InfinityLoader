#pragma once

// Linux stand-ins for the Win32 names the shared code uses: only where the semantics map 1:1.
// Anything else is an `#else` branch at its call site. Included from dll_api.h.

// System headers first: shared_state_mapped_memory_macros.h later defines pause() and debug(), and
// infinity_loader_common_types.h defines printf away. The std ones are what MSVC pulls in transitively.
#include <algorithm>
#include <cerrno>
#include <climits>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <format>
#include <fstream>
#include <limits>
#include <list>
#include <sstream>

#include <alloca.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <strings.h>
#include <sys/syscall.h>
#include <unistd.h>

///////////
// Types //
///////////

typedef char TCHAR;
#define TEXT(x) x

typedef uint32_t DWORD;
typedef int32_t LONG;
typedef unsigned int UINT;
typedef unsigned char byte;

typedef void* HANDLE; // An fd, cast: open()'s -1 is INVALID_HANDLE_VALUE
typedef void* HMODULE;
typedef void* HWND;
typedef intptr_t (*FARPROC)();

///////////////
// Constants //
///////////////

#define MAX_PATH PATH_MAX
#define IMAGE_SIZEOF_SHORT_NAME 8
#define ERROR_SUCCESS 0
#define FALSE 0
#define ERROR_FILE_NOT_FOUND 2 // == ENOENT, so GetLastError() reads it either way
#define ERROR_MORE_DATA 234
#define INVALID_HANDLE_VALUE (reinterpret_cast<HANDLE>(static_cast<intptr_t>(-1)))
#define _TRUNCATE (static_cast<size_t>(-1))
#define MAXBYTE 0xff

#define PAGE_READONLY 0x02
#define PAGE_READWRITE 0x04
#define PAGE_EXECUTE_READ 0x20
#define PAGE_EXECUTE_READWRITE 0x40

#define IDOK 1
#define MB_ICONERROR 0x10
#define MB_ICONWARNING 0x30
#define MB_ICONINFORMATION 0x40
#define MB_SYSTEMMODAL 0x1000

#define GENERIC_WRITE 0x40000000
#define CREATE_ALWAYS 2
#define FILE_SHARE_READ 0x1 // Ignored: POSIX files are always shared
#define FILE_ATTRIBUTE_NORMAL 0x80

/////////
// CRT //
/////////

template<typename T, size_t N>
constexpr size_t _countof(T (&)[N]) { return N; }

// Only the _TRUNCATE form is used: -1 on truncation, the output still NUL-terminated.
inline int _vsnprintf_s(char* buffer, size_t size, size_t, const char* format, va_list args) {
	const int written = vsnprintf(buffer, size, format, args);
	return written >= 0 && static_cast<size_t>(written) < size ? written : -1;
}

// Aborts on overflow, like MSVC's default invalid-parameter handler.
inline int memcpy_s(void* dest, size_t destSize, const void* src, size_t count) {
	if (count > destSize) abort();
	memcpy(dest, src, count);
	return 0;
}

#define _tcschr strchr

// MSVC's defaults: overflow aborts (the invalid-parameter handler), the output is always NUL-terminated.
inline int strcpy_s(char* dest, size_t destSize, const char* src) {
	const size_t length = strlen(src);
	if (length >= destSize) abort();
	memcpy(dest, src, length + 1);
	return 0;
}

template<size_t N>
inline int strncpy_s(char (&dest)[N], const char* src, size_t count) {
	const size_t length = strnlen(src, count);
	if (length >= N) abort();
	memcpy(dest, src, length);
	dest[length] = '\0';
	return 0;
}

#define _stricmp strcasecmp
// shortcut: bytewise ASCII case folding, not multibyte-aware; upgrade if script names ever carry non-ASCII text
inline int _mbsicmp(const unsigned char* a, const unsigned char* b) {
	return strcasecmp(reinterpret_cast<const char*>(a), reinterpret_cast<const char*>(b));
}
inline time_t _time64(time_t* out) { return time(out); }
inline tm* _localtime64(const time_t* t) { return localtime(t); }

///////////
// Win32 //
///////////

inline DWORD GetLastError() { return errno; }

inline HANDLE GetCurrentProcess() { return INVALID_HANDLE_VALUE; } // The Win32 pseudo-handle is -1 too

inline DWORD GetCurrentThreadId() { return static_cast<DWORD>(syscall(SYS_gettid)); } // glibc 2.28 has no gettid()

inline HMODULE LoadLibraryA(const char* name) {
	HMODULE handle = dlopen(name, RTLD_NOW);
	if (handle == nullptr) {
		fputs(dlerror(), stderr); // errno says nothing about why dlopen failed
		fputc('\n', stderr);
	}
	return handle;
}
#define LoadLibrary LoadLibraryA

inline FARPROC GetProcAddress(HMODULE module, const char* name) {
	return reinterpret_cast<FARPROC>(dlsym(module, name));
}

inline int VirtualProtect(void* address, size_t size, DWORD protection, DWORD* oldProtection) {
	int prot;
	switch (protection) {
		case PAGE_READONLY:          prot = PROT_READ; break;
		case PAGE_READWRITE:         prot = PROT_READ | PROT_WRITE; break;
		case PAGE_EXECUTE_READ:      prot = PROT_READ | PROT_EXEC; break;
		case PAGE_EXECUTE_READWRITE: prot = PROT_READ | PROT_WRITE | PROT_EXEC; break;
		default: errno = EINVAL; return 0;
	}
	const uintptr_t pageSize = sysconf(_SC_PAGESIZE);
	const uintptr_t start = reinterpret_cast<uintptr_t>(address) & ~(pageSize - 1);
	// shortcut: mprotect can't report the old protection; parse /proc/self/maps if a caller ever restores from it
	*oldProtection = PAGE_EXECUTE_READ;
	return mprotect(reinterpret_cast<void*>(start), reinterpret_cast<uintptr_t>(address) + size - start, prot) == 0;
}

inline DWORD GetModuleFileName(HMODULE module, char* buffer, DWORD size) {
	// shortcut: only the main executable (NULL); module handles need dlinfo, add it when a shared caller passes one
	if (module != nullptr || size == 0) {
		errno = EINVAL;
		return 0;
	}
	const ssize_t length = readlink("/proc/self/exe", buffer, size - 1);
	if (length < 0) return 0;
	buffer[length] = '\0';
	return static_cast<DWORD>(length);
}

// shortcut: doesn't block, so Pause=1 doesn't pause; Phase 3's console row decides
inline int MessageBoxA(HWND, const char* text, const char* caption, UINT) {
	fprintf(stderr, "[%s] %s\n", caption ? caption : "", text ? text : ""); // Win32 takes NULL for both
	return IDOK;
}
#define MessageBox MessageBoxA

struct SYSTEM_INFO {
	DWORD dwPageSize;
	DWORD dwAllocationGranularity;
};

inline void GetSystemInfo(SYSTEM_INFO* info) {
	info->dwPageSize = info->dwAllocationGranularity = static_cast<DWORD>(sysconf(_SC_PAGESIZE));
}

// shortcut: only GENERIC_WRITE + CREATE_ALWAYS (unzipCurrentFile, the loader log); add the other flags when a caller needs them
inline HANDLE CreateFile(const char* path, DWORD access, DWORD, void*, DWORD disposition, DWORD, HANDLE) {
	if (access != GENERIC_WRITE || disposition != CREATE_ALWAYS) {
		errno = EINVAL;
		return INVALID_HANDLE_VALUE;
	}
	return reinterpret_cast<HANDLE>(static_cast<intptr_t>(open(path, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644)));
}

inline int WriteFile(HANDLE file, const void* buffer, DWORD count, DWORD* written, void*) {
	const ssize_t result = write(static_cast<int>(reinterpret_cast<intptr_t>(file)), buffer, count);
	if (result < 0) return 0;
	*written = static_cast<DWORD>(result);
	return 1;
}

inline int CloseHandle(HANDLE handle) {
	return close(static_cast<int>(reinterpret_cast<intptr_t>(handle))) == 0;
}

inline int CopyFile(const char* from, const char* to, int failIfExists) {
	std::error_code error;
	std::filesystem::copy_file(from, to, failIfExists ? std::filesystem::copy_options::none
		: std::filesystem::copy_options::overwrite_existing, error);
	errno = error.value();
	return !error;
}

// The Win32 profile API, implemented in InfinityLoaderCommon (infinity_loader_common.cpp)
__attribute__((visibility("default"))) DWORD GetPrivateProfileString(const char* section, const char* key,
	const char* defaultValue, char* buffer, DWORD size, const char* path);
__attribute__((visibility("default"))) int WritePrivateProfileString(const char* section, const char* key,
	const char* value, const char* path);
__attribute__((visibility("default"))) DWORD GetPrivateProfileSectionNames(char* buffer, DWORD size, const char* path);
