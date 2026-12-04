# Phase 2: Portability layer (detailed plan)

Parent: [master-plan.md](master-plan.md), section "Phase 2". Where it disagrees with the master plan's Phase 2 sketch, this file wins. "Deviations" lists every place where it does.

## Context
Phase 1c recorded the Windows behaviour baseline. Phase 2 is the first phase that edits sources. It does the **mechanical** part of the port:
- Win32 types and the 1:1 Win32/CRT calls get Linux stand-ins in one header.
- Code that is MSVC-only C++ gets fixed so GCC accepts it.
- Path separators stop being hard-coded.

The non-1:1 work stays in Phase 3, which is the master plan's table: launch/inject, shared memory, DLL entry, image/`.text`, AllocateNear, INI, console, crash handler, AssemblyWriter SysV, function tables. After Phase 2, Phase 3 only has to deal with semantics, not with compile noise.

**Nothing links on Linux after Phase 2.** Every module links InfinityLoaderCommon, and all six of Common's TUs contain Phase 3 code. So the gate is: every TU that needs only Phase 2 compiles; the rest fail **only** on Phase 3 items; the shims are proven against real Win32 by a unit test; Windows stays green. `IL_UNPORTED` stays unchanged.

## Ground rules
- The master plan rules apply: Linux code goes into `#ifdef _WIN32 / #else` branches in the existing files. No moves, and the vcxproj files don't change.
- **A shared line may be edited only if MSVC preprocesses it to the same tokens.** Examples: `"{}" str`, `TEXT(...)` instead of `L"..."` (the build is UNICODE), `typename`, `reinterpret_cast<void*>`, and `fopenT` instead of `_wfopen`. Anything that changes Windows behaviour goes into an `#ifdef`.
- **Shims only where the Win32 semantics map 1:1.** A call with different semantics is left alone for its Phase 3 `#else` branch.
- **Code that belongs to a Phase 3 table row isn't touched here**, even when a Phase 2 fix would apply, because Phase 3 rewrites it. That covers `crash_handler.cpp`, `infinity_loader.cpp`, `shared_state_mapped_memory.cpp`, `assembly_writer.cpp`'s ABI code, the image code in `shared_state.cpp`/`protection_util.cpp`, AllocateNear, INI, console/stdio and `RtlAddFunctionTable`.

## What the code dictates (found by a dry-run compile)
I ran a dry run: every core TU, compiled with GCC 14 against empty stand-in Win32 headers, then against a draft shim (in the scratchpad, no repo edits).
| Fact | Source | Consequence |
|---|---|---|
| The build is `CharacterSet=Unicode` in every vcxproj, so on Windows `TCHAR`=`wchar_t` and `String`=`std::wstring`. Linux has no `UNICODE`, so `String`=`std::string`. | `*.vcxproj`, `infinity_loader_common_types.h:22-46` | `TEXT`/`String`/`fopenT` already switch. Only the bare `L"…"`/`_wfopen` sites need fixing. |
| 7 Common headers `#include <Windows.h>` directly; `lua_provider_api_core.h` and `infinity_loader_util_api.h` do so *before* `dll_api.h`. `dll_api.h` is the one header every chain reaches. `pointers.h` includes nothing. | `headers/common/*`, `headers/InfinityLoaderCommon/*` | The platform switch goes in `dll_api.h`, and each header's `#include <Windows.h>` gets `#ifdef _WIN32`. |
| `unsigned __int16` appears in `lua_provider_api_core.h:119-122`, in the Lua structs and in 30+ other places. A `typedef` can't take `unsigned`. | dry run | `__int8..64` must be **macros**. `__cdecl/__stdcall/__fastcall` appear in typedefs reached before any shared header (`pointers.h`). → Both become CMake `add_compile_definitions`, which also covers the IDA-generated headers in Phase 4. |
| `shared_state_mapped_memory_macros.h:25` has `#define pause() …`. `<unistd.h>` declares `pause(void)`. | dry run: "macro pause passed 1 arguments" | `platform_linux.h` must include `<unistd.h>` (and the other system headers) itself, before that macro exists. |
| MSVC pulls `<list>`, `<sstream>`, `<fstream>`, `<cstdint>`, `<cstdarg>`, `<cstring>` and `<limits>` in transitively; GCC doesn't. | dry run: `'list' in namespace 'std'`, `numeric_limits` incomplete | `platform_linux.h` includes them. No Windows edit is needed. |
| `_WIN64` means "64-bit" in `ini_util.cpp:387,450` (QWORD), in `infinity_loader_dll.cpp:775,824,1010,1592,1642,1650,1670` (Read64/ReadU64/Write64/`Architecture`) and in `lua_implementation.h:2` (x64 Lua structs). It means "Windows" at `:841,1657` (Rtl*), `:2079` (kernelbase), in `assembly_writer.cpp` and in `shared_state_mapped_memory.cpp:25`. | grep | Only the "64-bit" sites become `#if defined(_WIN64) \|\| defined(__x86_64__)`. The rest belong to Phase 3. |
| GCC rejects MSVC-only constructs: the `"{}"##str` paste (`infinity_loader_dll.cpp:45`, `lua_bindings_core.cpp:16`); a function pointer passed as `void*` (`lua_bindings_core.cpp:342` `exportPattern`, `infinity_loader_dll.cpp:1895-1896` `free`/`malloc`); a missing `typename` (`template_functions.h:97`); a function declared extern, then defined `static` (`getMyPath`, `infinity_loader_common.h:41` vs `infinity_loader_common.cpp:717`); `L"Hardcoded_"#funcName` (`lua_bindings_core.cpp:339`). | dry run | These are portable fixes on the shared lines. |
| `VirtualProtect`'s old-protection output is thrown away (`protection_util.cpp:194`) or used only by kernelbase code (Windows-only, Phase 3). | grep | The shim doesn't need to report the old protection: `shortcut:`. |
| `GetModuleFileName(NULL, …)` is the only call left in shared code (`getMyPath`). The calls that pass a module handle are in Phase 3 image code. | grep | The shim handles `NULL` (`/proc/self/exe`) only; a non-NULL handle fails with `EINVAL`. |
| `file_util.cpp`'s `getWriteableDirectory` (`SHGetFolderPath(CSIDL_MYDOCUMENTS)`) and `unzipCurrentFile` (`CreateFile`/`WriteFile`/`CloseHandle`) are in **neither** master-plan table. The Linux game keeps its user data under `$HOME/.local/share/` (strings in `baldursgate`: `HOME`, `/.local/share/`; dirs such as `~/.local/share/Baldur's Gate - Enhanced Edition` exist on the Deck). | grep, `strings` | Both go into Phase 2:<br>- `CreateFile`/`WriteFile`/`CloseHandle` become 1:1 shims, with `HANDLE` holding an fd and `open()`'s −1 equal to `INVALID_HANDLE_VALUE`;<br>- `getWriteableDirectory` gets a 4-line `#else` branch. |
| `wchar_zopen_file` is defined unconditionally but used only under `#ifdef UNICODE`. | `file_util.cpp:75-108` | Its definition goes under the same `#ifdef UNICODE`. |
| The 1c unit tests are built on Windows by globbing `tests/unit/*_test.cpp`, and `run_e2e.py` runs every `unit_*` binary into its table. | `build_targets.py:53`, `run_e2e.py:203` | A portable `platform_test.cpp` runs against **real Win32** natively and under Wine, and against the shims on Linux. One file serves as both the reference and the check. |

## Deviations from the master plan's Phase 2 sketch
- **`platform_linux.h` is included from `dll_api.h`, not from `infinity_loader_common_types.h`.** `lua_provider_api_core.h` and the `*_pointers.h` headers never include `infinity_loader_common_types.h`.
- **The compiler keywords (`__int8..64`, `__cdecl/__stdcall/__fastcall`) are CMake definitions, not header typedefs.** `unsigned __int16` needs a macro, and `pointers.h` comes before any shared header.
- **Backslashes use a `PATH_SEP` macro instead of `std::filesystem::path` operators.** The macro keeps the Windows tokens identical and adds no type conversions:
  - `TEXT("dlc") PATH_SEP TEXT("*.zip")` becomes `L"dlc" L"\\" L"*.zip"` on Windows;
  - `PATH_SEP_A` is for the `StringA` sites.
- **The shim list is trimmed to what shared code calls:**
  - dropped, because nothing calls them: `FreeLibrary`, `_stricmp`, `strncpy_s`, `strcpy_s` (Phase 3 image code only);
  - added: `GetModuleFileName`, `GetSystemInfo`, `CreateFile`/`WriteFile`/`CloseHandle`, `_tcschr`, `byte`, `FARPROC`, `HWND`, `MAX_PATH`, `IMAGE_SIZEOF_SHORT_NAME`, `INVALID_HANDLE_VALUE`.
- **The `.def` replacement is deferred.** `Init` stops being looked up by name: Phase 3's constructor calls it. `InitBindings`/`OpenBindings` get `extern "C"` when Phase 3/4 first `dlsym`s them.
- **Adds `getWriteableDirectory` and unzip file writing** (see the facts table).
- **Adds a minimal `linux` CI job** (`pixi run test`). The master plan's Phase 3 self-checks already say "CTest, run in CI"; this brings the job forward one phase, so Phase 2's Linux test gates PRs. Phase 5 still adds packaging and the release job.

## Deliverables

### 1. Plan bookkeeping
This file, plus its link in `master-plan.md` (Phase 2 heading) and the Phase 3 handoff pointer (step 9).

### 2. `InfinityLoaderCommon/headers/common/platform_linux.h` (new, about 90 lines, Linux only)
1. **System and std headers first**, before any project macro (`pause()`/`debug()`, and `#define printf error`): `<cerrno> <climits> <cstdarg> <cstdint> <cstdio> <cstdlib> <cstring> <fstream> <limits> <list> <sstream> <dlfcn.h> <fcntl.h> <sys/mman.h> <sys/syscall.h> <unistd.h>`.
2. **Types:**
   - `TCHAR`=`char`, `TEXT(x) x`;
   - `DWORD`=`uint32_t`, `LONG`=`int32_t`, `UINT`, `byte`;
   - `HANDLE`/`HMODULE`/`HWND`=`void*`;
   - `FARPROC`=`intptr_t(*)()`.
3. **Constants:**
   - `MAX_PATH`=`PATH_MAX`, `IMAGE_SIZEOF_SHORT_NAME` 8, `ERROR_SUCCESS` 0;
   - `INVALID_HANDLE_VALUE`=`(HANDLE)(intptr_t)-1`, `_TRUNCATE`;
   - `PAGE_READONLY/READWRITE/EXECUTE_READ/EXECUTE_READWRITE`;
   - `MB_ICONERROR/WARNING/INFORMATION`, `MB_SYSTEMMODAL`;
   - `GENERIC_WRITE`, `CREATE_ALWAYS`, `FILE_ATTRIBUTE_NORMAL`.
4. **CRT:**
   - `_countof` (an array template);
   - `_vsnprintf_s`: `vsnprintf`, returning −1 on truncation like MSVC (the output is still NUL-terminated);
   - `memcpy_s`: aborts on overflow, like MSVC's default invalid-parameter handler;
   - `#define _tcschr strchr`.
5. **Win32, all `inline`:**
   - `GetLastError` returns `errno`;
   - `GetCurrentThreadId` calls `syscall(SYS_gettid)` (glibc 2.28 has no `gettid()`);
   - `LoadLibraryA`/`LoadLibrary` call `dlopen(name, RTLD_NOW)` and on failure print `dlerror()` to stderr, because `errno` says nothing about a failed `dlopen`;
   - `GetProcAddress` calls `dlsym`;
   - `VirtualProtect` page-aligns, maps `PAGE_*` to `PROT_*`, and fails on an unknown flag with `EINVAL`. The old protection is set to `PAGE_EXECUTE_READ`, with the comment `shortcut: mprotect can't report the old protection; parse /proc/self/maps if a caller ever restores from it`;
   - `GetModuleFileName`: `NULL` reads `/proc/self/exe` with `readlink`; anything else returns 0 with `EINVAL` and a `shortcut:` comment;
   - `MessageBoxA`/`MessageBox` print `[caption] text` to stderr and return `IDOK`, with `shortcut: doesn't block, so Pause=1 doesn't pause; Phase 3 console row`;
   - `GetSystemInfo` fills a `SYSTEM_INFO` with `dwPageSize` and `dwAllocationGranularity` (both from `sysconf(_SC_PAGESIZE)`);
   - `CreateFile`: only `GENERIC_WRITE` + `CREATE_ALWAYS` (`O_WRONLY|O_CREAT|O_TRUNC|O_CLOEXEC`, 0644); any other flag fails with `EINVAL`, with a `shortcut:` comment;
   - `WriteFile` uses `write()`, and `CloseHandle` uses `close()`.
   - This sets a convention: **on Linux a `HANDLE` holds an fd.** Phase 3's stdio handles use the same convention.

### 3. Hook the header in (Windows preprocesses to the same tokens)
- `dll_api.h`: wrap the existing six `IMPORT/EXPORT` lines in `#ifdef _WIN32`. The `#else` branch:
  - includes `platform_linux.h`;
  - defines `IMPORT`/`EXPORT` as `__attribute__((visibility("default")))`, with `EXTERN_*`/`EXTERN_C_*` built on top. `IMPORT` must be visible too: a hidden declaration of a symbol from another `.so` won't link.
  - `EXTERN_C_SYMBOL` (unused) stays as it is.
- `#ifdef _WIN32` around `#include <Windows.h>` in:
  - `infinity_loader_common_types.h`
  - `lua_provider_api_core.h`
  - `infinity_loader_util_api.h`
  - `shared_state_types_api.h`
  - `shared_state_mapped_memory_types_api.h`
  - `shared_state_types.h`
  - `shared_state_mapped_memory_types.h`
- `file_util.cpp`: the same guard around `<ShlObj_core.h>` and `<tchar.h>`.
- `CMakeLists.txt`, near the top: `add_compile_definitions(__cdecl= __stdcall= __fastcall= __int8=char __int16=short __int32=int "__int64=long long")`, with a one-line comment: "MSVC keywords: `unsigned __int16` needs macros, and pointers.h is included before any shared header".

### 4. Portable C++ fixes on shared lines (each is token-identical under MSVC)
| File | Change |
|---|---|
| `infinity_loader_dll.cpp:45`, `lua_bindings_core.cpp:16` | `"{}"##str` → `"{}" str` |
| `lua_bindings_core.cpp:339` | `L"Hardcoded_"#funcName` → `TEXT("Hardcoded_"#funcName)` |
| `lua_bindings_core.cpp:342` | `exportPatternInternal(patternName, reinterpret_cast<void*>(func))` |
| `infinity_loader_dll.cpp:1895-1896` | `reinterpret_cast<void*>(free)` and `reinterpret_cast<void*>(malloc)` |
| `template_functions.h:97` | `const typename StringType::value_type` |
| `infinity_loader_common.cpp:717` | drop `static` from `getMyPath` (the header already declares it extern) |
| `LuaProvider52/.../lua_provider.cpp:160`, `LuaJITProvider/.../lua_provider.cpp:273` | `_wfopen` → `fopenT`. On Linux the `lua_wfopen` pattern is `fopen` (`char*`); the EEex-side consumer is out of repo (Phase 4 note). |
| `file_util.cpp:75-98` | `wchar_zopen_file` goes under `#ifdef UNICODE`, like its only use at `:105` |
| the `_WIN64`="64-bit" sites in the facts table | `#if defined(_WIN64) \|\| defined(__x86_64__)`. `:1592` becomes `#if defined(_WIN64) \|\| defined(__x86_64__)` / `#elif _WIN32` / `#else #error`. |

### 5. Path separators
- `infinity_loader_common_types.h` gains two lines inside an `#ifdef _WIN32` pair:
  - `PATH_SEP` = `TEXT("\\")` / `"/"`;
  - `PATH_SEP_A` = `"\\"` / `"/"`.
- Sites that change:
  - `file_util.cpp:310,311,322,327,328`
  - `lua_util.cpp:24,25`
  - `infinity_loader_dll.cpp:307`
  - `infinity_loader_common.cpp:714` (`find_last_of(PATH_SEP)`), `:725,727` (`PATH_SEP`), `:732` (`PATH_SEP_A`)
- Example: `TEXT("dlc\\*.zip")` → `TEXT("dlc") PATH_SEP TEXT("*.zip")`.
- Not changed: `crash_handler.cpp` and `protection_util.cpp:57`, which belong to Phase 3.

### 6. `file_util.cpp` `getWriteableDirectory` `#else`
- `$HOME` + `"/.local/share"`, which is where the Linux engine keeps its data.
- A missing `$HOME` returns `ERROR_FILE_NOT_FOUND`-style −1 and logs the same `[!]` line, so the caller skips the documents zips the way it does today.

### 7. `tests/unit/platform_test.cpp` (new, about 45 lines; one file for both platforms)
- It includes `infinity_loader_common_types.h` + `unit.h`, so it uses real Win32 on Windows and the shims on Linux.
- Checks:
  - `_vsnprintf_s`: a string that fits returns its length; a truncated one returns −1 and is NUL-terminated at `size-1`;
  - `VirtualProtect` on an **unaligned** address inside the test's own `.text`: RWX returns success, a volatile self-rewrite of one byte doesn't fault, RX returns success. This mirrors `setSegmentProtection`;
  - `GetModuleFileName(nullptr)` contains `unit_platform`;
  - `GetSystemInfo().dwAllocationGranularity` is ≥ 4096 and a power of two;
  - `CreateFile`/`WriteFile`/`CloseHandle` write `abc` to a temp file, which is read back and removed.
- Windows: `build_targets.py` already globs it in, and `run_e2e.py` already runs it, natively and under Wine. No Windows tooling edit.
- Linux (`CMakeLists.txt`, Tests section): `add_executable(unit_platform …)` with `IL_COMMON_INCLUDES` + `tests/unit`, links `dl` (the 2.28 sysroot keeps `dlopen` in libdl), and `add_test(NAME unit_platform COMMAND unit_platform)`.

### 8. CI: `linux` job in `.github/workflows/build.yml`
- `ubuntu-24.04`: checkout, `prefix-dev/setup-pixi@v0.11.3` (`cache: true`), `pixi run test`.
- Update the header comment ("Phase 5 adds the linux and release jobs") to say that Phase 5 adds packaging and the release job.

### 9. Handoff notes for Phase 3 (added to the master plan's Phase 3 table/notes in step 1)
- **INI row:**
  - `template_functions.h` calls `GetPrivateProfileString`/`WritePrivateProfileString` directly, and `infinity_loader_dll.cpp` calls `GetPrivateProfileSectionNames`.
  - The portable reader should therefore **provide those three Win32 names**: declared in `platform_linux.h`, implemented in Common. Then no call site changes.
  - It must keep `ERROR_FILE_NOT_FOUND` (=2=`ENOENT`) and `ERROR_MORE_DATA` semantics.
- **`HANDLE` = fd** is the convention for the stdio handles (`SharedIO`).
- **`.def` exports:**
  - `InitBindings`/`OpenBindings` need `extern "C"` + `EXPORT` where they're defined, as soon as the `bindings` scenario runs on Linux;
  - `Init` isn't looked up by name on Linux.
- **The residual compile errors** after Phase 2 are the Phase 3 entry list (see Gate check 2).

## Commits (on `linux-port`)
1. `docs(plan): add detailed Phase 2 plan`
2. `port: add the Linux platform layer`: steps 2, 3.
3. `port: make shared code compile with GCC`: steps 4, 5, 6.
4. `test: check the Win32 shims on both platforms`: step 7.
5. `ci: add the linux job`: step 8.
6. After the gate: `docs(plan): record Phase 2 as built`.

## Gate (verification)
1. **Linux, `pixi run test`:** the build stays green, and CTest passes `check_deps_rejects_foreign` + `unit_platform`.
2. **Linux compile check:**
   - Run: `pixi run cmake --build build --target InfinityLoaderCommon LuaProvider52 LuaJITProvider InfinityLoaderUtil InfinityLoader InfinityLoaderDLL LuaBindingsCore -- -k 0 2>&1 | grep -o '^FAILED: .*\.o' | sort`.
   - It must list **exactly** these TUs, each of which holds a Phase 3 row:
     - `assembly_writer.cpp` (SysV)
     - `infinity_loader_common.cpp` (console, INI, AllocateNear)
     - `shared_state.cpp` (image)
     - `shared_state_mapped_memory.cpp` (shared memory)
     - `template_functions.cpp`, `template_function_instantiations.cpp` (INI)
     - `crash_handler.cpp`
     - `infinity_loader.cpp` (launch)
     - `infinity_loader_dll.cpp` (console, DLL entry, crash, INI, Rtl*)
     - `protection_util.cpp` (image)
   - Everything else must compile: both providers (6 TUs), Util `common`/`main`, the loader's `common`, DLL `common`/`ini_util`/`lua_util`/`pointers`/`file_util`, and all 9 LuaBindingsCore TUs.
   - For each failing TU, record its undeclared identifiers in the as-built notes as the Phase 3 entry list. Any error that isn't a Phase 3 item (a paste, a cast, `typename`, a missing std include, `__int`) is a Phase 2 miss: fix it.
3. **Windows:**
   - Push the branch. CI `windows` + `wine` must be green, with the 1c table unchanged.
   - `unit/platform` must PASS natively **and** under Wine: that proves the test's expectations are Win32's.
   - The new `linux` job must be green.
   - Locally: `pixi run test-wine` against the new artifact.
4. **`git diff master -- '*.vcxproj'`** is empty.
5. `sceptical-validator` until PASS; then the as-built notes.

## Risks
- **`__int64` is `long long`, but `int64_t` and `lua_Integer` (`ptrdiff_t`) are `long` on Linux.** That can cause overload or template ambiguity. The dry run compiled the providers cleanly with `long long`; watch for it in Phase 3 TUs.
- **`GetLastError()` numbers differ from Win32 in log lines.** Only `ERROR_SUCCESS` and `ERROR_FILE_NOT_FOUND` are compared in shared code, and both match `errno`.
- **RWX `mprotect` on a hardened kernel** (SELinux `execmod`) would fail `unit_platform`. The Deck and ubuntu runners allow it, and the loader needs it anyway.
- **The `pause()`/`debug()` macros vs system headers:** any system header first included after `shared_state_mapped_memory_macros.h` that declares `pause`/`debug` breaks. `platform_linux.h` takes the known ones; add more there if Phase 3 hits one.

## Not in Phase 2 (deliberately)
- Everything in the master plan's Phase 3 table.
- `EXTERN_C_SYMBOL` (unused).
- `extern "C"` on `InitBindings`/`OpenBindings`.
- Changes to `IL_UNPORTED`.
- EEex/LuaBindings generated code (Phase 4).
- A dlinfo-based `GetModuleFileName(handle)`.
- A real old-protection result from `VirtualProtect`.

## As built
Commits: `6e30ec5` (port), `81baf3f` (test), `8ef43d3` (ci), then after review `e463546` (job timeouts), `6f7eb60` (NULL-safe `MessageBox`), `19ec91d` (test fix). CI run 47359663880.

**Gate results**
- Linux `pixi run test`: `check_deps_rejects_foreign` and `unit_platform` (8 checks) pass. A sabotaged `_vsnprintf_s` gives `FAIL vsnprintf_truncates`; a non-aligned `VirtualProtect` gives `FAIL protect_rx`/`protect_rwx`. Both bite.
- Linux compile check: exactly the 10 expected TUs fail. The other 32 compile: both providers, Util `common`/`main`, the loader's `common`, DLL `common`/`ini_util`/`lua_util`/`pointers`/`file_util`, and all 9 LuaBindingsCore TUs.
- `git diff master -- '*.vcxproj'` is empty.
- Windows: CI `windows`, `wine` and `linux` are green. `unit/platform PASS 8 checks` appears natively and under Wine, and the rest of the table matches 1c.
- `sceptical-validator`: PASS.

**Phase 3 entry list.** These are the residual errors, from compiling each failing TU against empty stand-in Win32 headers.
| TU | Undeclared / failing | Phase 3 row |
|---|---|---|
| `assembly_writer.cpp` | `#error "WriteArgImmediate64() is x64 only"` | AssemblyWriter |
| `infinity_loader_common.cpp` | `<io.h>`; `GetStdHandle`/`SetStdHandle`/`DuplicateHandle`/`GetCurrentProcess`/`GetFileType`/`FILE_TYPE_CHAR`/`STD_*_HANDLE`/`_open_osfhandle`/`_dup2`/`_fileno`/`_close`/`_O_TEXT`/`freopen_s`/`fopen_s`+`errno_t` | Console |
| | `GetPrivateProfileString`/`WritePrivateProfileString`/`ERROR_FILE_NOT_FOUND`/`ERROR_MORE_DATA` | INI |
| | `VirtualAlloc`/`MEM_COMMIT`/`MEM_RESERVE`/`ERROR_INVALID_ADDRESS` | AllocateNear |
| `shared_state.cpp` | `<dbghelp.h>`/`<psapi.h>`; `EnumProcessModules`/`GetCurrentProcess`/`ImageNtHeader`/`IMAGE_NT_HEADERS`/`IMAGE_SECTION_HEADER`/`strcpy_s` | Image / `.text` |
| `shared_state_mapped_memory.cpp` | `CreateFileMapping`/`MapViewOfFile`/`UnmapViewOfFile`/`FILE_MAP_ALL_ACCESS` | Shared memory |
| `template_functions.cpp`, `template_function_instantiations.cpp` | `GetPrivateProfileString`/`WritePrivateProfileString`/`ERROR_FILE_NOT_FOUND` (from `template_functions.h`) | INI |
| `crash_handler.cpp` | `EXCEPTION_POINTERS` (`DumpCrashInfo`, also through `infinity_loader_util_api.h`), dbghelp | Crash handler |
| `infinity_loader.cpp` | process/job/thread-context APIs, `__try/__except`, console, version resources, `_MSVC_LANG` | Launch and inject |
| `infinity_loader_dll.cpp` | `<conio.h>`/`_getch`, `AttachConsole`/`FreeConsole`/`GetConsoleWindow`/`ShowWindow`, `OpenProcess`/`DuplicateHandle`/`Get`/`SetStdHandle`/`GetFileType` | Console |
| | `__try/__except`/`GetExceptionInformation`/`SetUnhandledExceptionFilter`/`EXCEPTION_POINTERS` | DLL entry, crash handler |
| | `GetPrivateProfileSectionNames` | INI |
| | `RtlAddFunctionTable`/`RtlLookupFunctionEntry` | Function tables |
| `protection_util.cpp` | `<Windows.h>`/`<DbgHelp.h>`/`<Psapi.h>`; `EnumProcessModules`/`IMAGE_*`/`WORD`/`BYTE`/`GetModuleFileName(handle)` | Image / `.text` |

**Differences from the plan above.** The dry run used `-w` and faked `__declspec`, which hid the first three of these.
- `add_compile_options(-Wno-changes-meaning)`: GCC makes `LuaMode LuaMode();` inside `class SharedState` an error. Silencing it touches no source line, and the IDA headers in Phase 4 likely contain the same pattern.
- The providers' vendored `lua.h` redeclares the `LUA_*` globals with `__declspec(dllexport)`. The provider targets get `-D__declspec(x)=` as a compile *option*, because CMake silently drops function-style definitions. It isn't global: the Phase 4 IDA headers use `__declspec(align(...))`.
- `lua_implementation_x64.h`: `lua_longjmp::b` is `jmp_buf` on Linux (MSVC's `_SETJMP_FLOAT128 b[16]` doesn't exist there). It's only reached through `errorJmp` as a pointer; Phase 3's layout check still owns it.
- `platform_linux.h` also includes `<algorithm>` (`std::ranges::equal`) and `<format>`. `pointers.h` includes `<cstddef>`, because MSVC predefines `size_t`. `protection_util.hpp` guards its `Windows.h` too.
- Three more function-pointer → `void*` casts: `winMainHook`, `initLuaPatch` and `delayedMainCall` (`infinity_loader_dll.cpp:2002-2015`).
- `AssemblyWriter::WriteBytesToBuffer`: `va_arg(args, unsigned char)` became `static_cast<unsigned char>(va_arg(args, int))`. GCC compiles the old form to a trap ("if this code is reached, the program will abort"). MSVC reads the same byte both ways.
- The plan's three source commits were folded into one (`6e30ec5`): the changes interleave in the same headers.
- `loader_test.cpp`'s deletion note now says Phase 3, which reworks `startGame`; it said Phase 2.
- `unit_platform` doesn't rewrite its own `.text`, as step 7 planned. Doing that under OpenCppCoverage's debugger hung the coverage step every run (two CI probes: 37 s without the write, 35 s without the test). It changes protection on an unaligned address in a static page-aligned buffer instead.
- Every CI job has `timeout-minutes: 30`; GitHub's default is 6 h.
- The Linux `MessageBox` takes NULL text or caption, as Win32 does (`EEex_MessageBoxInternal(nil)` passes NULL).
