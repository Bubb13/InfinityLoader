// White-box tests of InfinityLoader.exe's error paths. Including the .cpp reaches its static functions, and
// macros put a fake in front of each Win32 call it checks, so any one of them can be made to fail.
// shortcut: pinned to the Windows launch code and its call order, so Windows-only (Linux has its own startGame); delete it, don't port it, if the Windows startGame changes.
#undef SHARED_MEMORY_DLL_HOST // the exe owns plain mapped memory, not the DLL's shared state
#include "infinity_loader_common_api.h"
#include "infinity_loader_util_api.h"
#include "unit.h"

#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>

static std::string g_fail; // the Win32 call to fail...
static int g_failAt = 1;   // ...on its g_failAt-th call
static int g_calls = 0;
static int g_boxes = 0;

static bool failNow(const char* name) {
	if (g_fail != name || ++g_calls != g_failAt) return false;
	SetLastError(ERROR_ACCESS_DENIED);
	return true;
}

#define FAKE(ret, name, failValue, params, args) \
	static ret il_##name params { return failNow(#name) ? failValue : ::name args; }
FAKE(HANDLE, CreateJobObjectW, NULL, (LPSECURITY_ATTRIBUTES a, LPCWSTR n), (a, n))
FAKE(BOOL, SetInformationJobObject, FALSE, (HANDLE j, JOBOBJECTINFOCLASS c, LPVOID i, DWORD s), (j, c, i, s))
FAKE(BOOL, CreateProcessW, FALSE, (LPCWSTR a, LPWSTR c, LPSECURITY_ATTRIBUTES p, LPSECURITY_ATTRIBUTES t, BOOL h,
	DWORD f, LPVOID e, LPCWSTR d, LPSTARTUPINFOW s, LPPROCESS_INFORMATION i), (a, c, p, t, h, f, e, d, s, i))
FAKE(BOOL, AssignProcessToJobObject, FALSE, (HANDLE j, HANDLE p), (j, p))
FAKE(BOOL, GetThreadContext, FALSE, (HANDLE t, LPCONTEXT c), (t, c))
FAKE(LPVOID, VirtualAllocEx, nullptr, (HANDLE p, LPVOID a, SIZE_T s, DWORD t, DWORD f), (p, a, s, t, f))
FAKE(BOOL, WriteProcessMemory, FALSE, (HANDLE p, LPVOID a, LPCVOID b, SIZE_T s, SIZE_T* w), (p, a, b, s, w))
FAKE(BOOL, SetThreadContext, FALSE, (HANDLE t, const CONTEXT* c), (t, c))
FAKE(DWORD, WaitForSingleObject, WAIT_FAILED, (HANDLE h, DWORD ms), (h, ms))
FAKE(HMODULE, GetModuleHandleW, NULL, (LPCWSTR n), (n))
FAKE(DWORD, GetModuleFileNameW, 0, (HMODULE m, LPWSTR b, DWORD s), (m, b, s))
FAKE(DWORD, GetFileVersionInfoSizeW, 0, (LPCWSTR f, LPDWORD h), (f, h))
FAKE(BOOL, GetFileVersionInfoW, FALSE, (LPCWSTR f, DWORD h, DWORD s, LPVOID d), (f, h, s, d))
FAKE(BOOL, VerQueryValueW, FALSE, (LPCVOID b, LPCWSTR s, LPVOID* o, PUINT l), (b, s, o, l))
FAKE(HANDLE, CreateFileW, INVALID_HANDLE_VALUE, (LPCWSTR n, DWORD a, DWORD s, LPSECURITY_ATTRIBUTES p, DWORD c,
	DWORD f, HANDLE t), (n, a, s, p, c, f, t))
// Never for real: the target must stay suspended, and the test's own output must stay where it is.
static DWORD il_ResumeThread(HANDLE) { return failNow("ResumeThread") ? (DWORD)-1 : 1; }
static BOOL il_SetStdHandle(DWORD, HANDLE) { return !failNow("SetStdHandle"); }
static void il_MessageBoxFormat(String, UINT, String, ...) { ++g_boxes; } // a real one blocks

#undef CreateJobObject
#undef CreateProcess
#undef GetModuleHandle
#undef GetModuleFileName
#undef GetFileVersionInfoSize
#undef GetFileVersionInfo
#undef VerQueryValue
#undef CreateFile
#define CreateJobObject il_CreateJobObjectW
#define SetInformationJobObject il_SetInformationJobObject
#define CreateProcess il_CreateProcessW
#define AssignProcessToJobObject il_AssignProcessToJobObject
#define GetThreadContext il_GetThreadContext
#define VirtualAllocEx il_VirtualAllocEx
#define WriteProcessMemory il_WriteProcessMemory
#define SetThreadContext il_SetThreadContext
#define ResumeThread il_ResumeThread
#define WaitForSingleObject il_WaitForSingleObject
#define GetModuleHandleW il_GetModuleHandleW
#define GetModuleFileNameW il_GetModuleFileNameW
#define GetFileVersionInfoSizeW il_GetFileVersionInfoSizeW
#define GetFileVersionInfoW il_GetFileVersionInfoW
#define VerQueryValueW il_VerQueryValueW
#define CreateFile il_CreateFileW
#define SetStdHandle il_SetStdHandle
#define MessageBoxFormat il_MessageBoxFormat
#define main il_loader_main
#include "../../InfinityLoader/source/InfinityLoader/infinity_loader.cpp"
#include "infinity_loader_common_shared_memory.cpp" // the exe's mapped-memory globals, as its common.cpp does
#undef main

static DWORD failing(const char* name, int at, DWORD (*fn)()) {
	g_fail = name;
	g_failAt = at;
	g_calls = 0;
	const DWORD result = fn();
	g_fail.clear();
	return result;
}

static void testStartGame() {
	// Every case fails before the target is resumed; the failure path terminates it. patchMainThread allocates and
	// writes the DLL name (1), allocates the code (2), writes "Init" (2), then the code (3).
	for (const auto& [name, at] : std::initializer_list<std::pair<const char*, int>>{
		{ "CreateJobObjectW", 1 }, { "SetInformationJobObject", 1 }, { "CreateProcessW", 1 },
		{ "AssignProcessToJobObject", 1 }, { "GetThreadContext", 1 }, { "VirtualAllocEx", 1 },
		{ "WriteProcessMemory", 1 }, { "VirtualAllocEx", 2 }, { "WriteProcessMemory", 2 }, { "WriteProcessMemory", 3 },
		{ "SetThreadContext", 1 },
		{ "ResumeThread", 1 }, { "WaitForSingleObject", 1 } }) {
		CHECK(std::string("start_game_fails_on_") + name + (at > 1 ? "_" + std::to_string(at) : ""),
			failing(name, at, startGame) == ERROR_ACCESS_DENIED);
	}
}

static DWORD loadedVersion() {
	DWORD a, b, c, d;
	return getLoadedDLLVersion(L"msvcp140.dll", a, b, c, d);
}

static void testVersion() {
	std::array<DWORD, 4> v{};
	CHECK("dll_version_reads", getLoadedDLLVersion(L"msvcp140.dll", v[0], v[1], v[2], v[3]) == 0 && v[0] == 14);
	for (const char* name : { "GetModuleHandleW", "GetModuleFileNameW", "GetFileVersionInfoSizeW",
		"GetFileVersionInfoW", "VerQueryValueW" }) {
		CHECK(std::string("dll_version_fails_on_") + name, failing(name, 1, loadedVersion) == ERROR_ACCESS_DENIED);
	}
	const std::array<DWORD, 4> min{ 14, 42, 34433, 0 };
	CHECK("version_newer_minor", checkVersion(min, { 14, 44, 0, 0 }));
	CHECK("version_equal", checkVersion(min, min));
	CHECK("version_older_build", !checkVersion(min, { 14, 42, 34432, 9 }));
}

static void testLogRedirect() {
	// A log file that can't be opened or bound warns and lets the game start.
	for (const auto& [name, at] : std::initializer_list<std::pair<const char*, int>>{
		{ "CreateFileW", 1 }, { "SetStdHandle", 1 }, { "SetStdHandle", 2 } }) {
		g_boxes = 0;
		CHECK(std::string("log_redirect_warns_on_") + name + (at > 1 ? "_2" : ""),
			failing(name, at, checkAutoRedirectToFile) == ERROR_SUCCESS && g_boxes == 1);
	}
}

static void all() {
	if (CreateMappedMemory(mappedMemoryHandle(), mappedMemory())) { // GetINIStr reads the Proton flag from it
		CHECK("create_mapped_memory", false);
		return;
	}
	workingFolder = std::filesystem::current_path().native() + TEXT("\\");
	iniPath = workingFolder + TEXT("il_loader.ini");
	exeName = TEXT("il_target.exe");
	exePath = workingFolder + exeName;
	std::ofstream(std::filesystem::path(iniPath), std::ios::binary) << "[General]\nLogFile=il_loader.log\n";
	testStartGame();
	testVersion();
	testLogRedirect();
}

UNIT_MAIN(all)
