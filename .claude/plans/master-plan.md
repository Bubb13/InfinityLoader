# Plan: native Linux InfinityLoader + EEex stack, and a CI release workflow

## Context
InfinityLoader only works on Windows. It starts the Windows game `.exe` suspended and injects code that calls `LoadLibrary`. EEex and LuaBindings are generated from an IDA export of the MSVC-compiled `Baldur.exe`. We want two things:
- **(a)** A native Linux build of the full stack (loader, core, Lua providers, LuaBindings, EEex) that runs against the native Linux game ELF.
- **(b)** A GitHub workflow that publishes a Windows x64 archive and a Linux archive. The Linux archive must not depend on any system library beyond the glibc the game already loads.

Decisions already made with the user: full EEex stack on native Linux; Windows CI builds x64 only.

Ground rules (CLAUDE.md): the Windows build keeps its vcxproj and its behaviour. Linux code goes into `#ifdef _WIN32 / #else` branches inside the existing files. Files are not moved. There is no Windows→CMake migration.

## Step 0: Persist this plan ✅
- This file (`.claude/plans/master-plan.md`) is the canonical copy; `CLAUDE.md` links to it. Tick off phases here as they land.
- A project memory points at it.

## Phase 0: Feasibility ✅ (done in planning, read-only)
Binaries checked: `/mnt/modbox/games/bgee/game/baldursgate`, `/mnt/modbox/games/bg2ee/game/baldursgateii`, `…/icewind dale enhanced edition/icewinddale`.
- **Engine version.** All three are engine **v2.7.x**: EEex's installer picked `v2.7.3.0`. Their section layout is identical, but each has a different BuildID. → On Linux, target **v2.7.3.0 only**. The v2.6.6.0 and PSTEE projects stay Windows-only.
- **Binary format.** x86-64 PIE (ASLR), built with GCC 13.3 on Ubuntu 24.04, needs glibc 2.38.
  - NEEDED: libopenal, libGL, libexpat, libstdc++, libm, libgcc_s, libc.
  - **SDL2 and Lua 5.2 are linked statically.**
- **Symbols.** The binaries are **not stripped**: 31,133 `.symtab` symbols, 19k of them mangled C++, but no DWARF.
  - Present: every `lua_*`/`luaL_*` function (138), `SDL_*` (571), `g_pBaldurChitin`, `CGameSprite::MakeLocal()`, and so on.
  - Only 470 symbols are in `.dynsym`, so `dlsym` can't see them. They have to be read from `.symtab`.
- **Existing db.** The installed Windows `infinityloader.db` has 848 sections: 85 `Hardcoded_*` and 763 others.
  - 351 of the 763 match an ELF symbol by plain name.
  - The rest are overloads written with parameter lists, which are fixable by matching demangled names with parameters, plus `Data-*`/`RetPtr` hook-site entries. Those hook sites stay byte patterns in the EEex repo.

What this changes in the plan:
- **Runtime symbol lookup instead of a generated db.** Pattern sections get a new key, `Symbol=<demangled name>`. The DLL parses `.symtab` of `/proc/self/exe` once and resolves `base + st_value`. That handles all three binaries, and future patches, with no per-binary addresses. `scripts/generate_linux_db.py` shrinks to emitting `Symbol=` entries for every name that matches.
- **Struct layouts come from the existing IDA header.** The Linux engine is the same source compiled by GCC, so compiling `Baldur-v2.7.3.0.h` with GCC gives Itanium layouts automatically, including `long` = 8 bytes. Only these need explicit fixes:
  - vtable slot order (Itanium),
  - MSVC `std::` containers → libstdc++,
  - `wchar_t`,
  - `packing.txt`.
  Offsets are checked against disassembly of accessors (Phase 4). A from-scratch Ghidra export is the fallback only.

## Phase 1a: Build system (pixi + CMake) ✅
- **`pixi.toml`** at the repo root, with platforms `linux-64` and `win-64`. Commit `pixi.lock`. Add `.pixi/` to `.gitignore`.
- **Dependencies:**
  - Shared: `python 3.12.*` (the generator needs ≥ 3.12), `gh`.
  - `linux-64` only: `cmake`, `ninja`, `make`, `patchelf`, `gxx_linux-64 14.*`, `sysroot_linux-64 2.28.*`. No `binutils`: the gcc package brings `$READELF`.
  - **Why a glibc 2.28 sysroot:** the binaries then run on any distro or Steam Runtime from 2018 onward. The game itself needs glibc 2.38, so 2.28 is far below that floor.
  - The conda toolchain's own `libstdcxx` is linked statically (see "No system dependencies" below). Its gcc `specs` file hard-codes `-rpath $PREFIX/lib` for every non-static link, so CMake runs `patchelf --set-rpath '$ORIGIN'` on every ELF it builds. `check-deps` enforces that.
- **Tasks:**
  - `build`: `cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build`. On win-64 the same task name runs `msbuild Deploy/Deploy.vcxproj …`, so the Windows build keeps its vcxproj.
  - `test`: `ctest --test-dir build --output-on-failure` (Linux).
  - `check-deps`: `scripts/check_linux_deps.sh build/stage`.
  - `package`: `cmake --install build --prefix build/stage`, then tar it on Linux; deploy-stage, then zip it on Windows.
  - `gen-bindings`: the `.sh` generator wrappers from Phase 4.
  - `gen-linux-db`: `python scripts/generate_linux_db.py "$GAME_EXE" "$WIN_DB"`.
  - `run`: `build/stage/InfinityLoader` with `cwd=$GAME_DIR`.
  - `publish`: `gh release create "$TAG" dist/*`.
  - `run`, `gen-bindings`, `gen-linux-db` and `publish` are added by the phase that first needs them (3/4/5), not in 1a.
  - The win-64 tasks don't build LuaJIT: Deploy never ships `lua51.dll`. Phase 1b's e2e test decides whether it's needed.
  - Each task lists its prerequisites in `depends-on` (for example, `package` depends on `build`).
- Add a root `CMakeLists.txt` (Linux only). It has one target per existing project, with sources from `file(GLOB_RECURSE)` over each project's `source/` dir. Include paths and defines (`ASMJIT_STATIC;ASMTK_STATIC`, no `UNICODE`) mirror the vcxproj. Output names follow the Windows ones: `InfinityLoader`, `libInfinityLoaderDLL.so`, `libLuaProvider.so`, and so on.
- Porting switch: all targets are declared in 1a; the `IL_UNPORTED` list at the top of `CMakeLists.txt` keeps them out of `all`. Phases 2–4 remove names as targets compile, and finally delete the list and the `OPTIONAL` install keyword.
- LuaJIT: `add_custom_command` copies `LuaJIT/` into `build/` (its make builds in-tree), runs `make libluajit.so` there and ships `libluajit-5.1.so.2`. LuaJITProvider dlopens it through the existing `[General] LuaLibrary` key.
- minizip/zlib: `lib/x64/*.lib` are Windows-only. On Linux, build zlib 1.3.1 and its `contrib/minizip` (`unzip.c`, `ioapi.c`) from one `FetchContent` tarball (pinned sha256) as static PIC libraries; InfinityLoaderDLL uses the fetched headers on Linux. Don't take them from conda: conda-forge ships them as shared libraries, and its `minizip` is minizip-ng, which has a different API.
- **No system dependencies:**
  - ~~The loader exe is linked `-static`.~~ Amended in 1a: the loader calls `DumpCrashInfo` in InfinityLoaderUtil, which links the runtime-swappable LuaProvider, so it links dynamically like every module (RUNPATH `$ORIGIN`; EEex installs flat into the game dir).
  - Every module is linked with `-static-libstdc++ -Wl,--exclude-libs,ALL -Wl,-z,defs -fvisibility=hidden`, so that the libstdc++ in our modules never interposes on the game's.
  - Amended in 1a: no `-static-libgcc`. The game already NEEDs `libgcc_s.so.1`, and one shared unwinder for all modules and LuaJIT avoids exceptions crossing several unwinder copies.
  - Allowed NEEDED: glibc (`libc`, `libm`, `libdl`, `libpthread`, `librt`, `ld-linux-x86-64`), `libgcc_s`, and libraries shipped in the stage. Allowed RPATH/RUNPATH: entries starting with `$ORIGIN`.
  - The glibc baseline and the compiler come from pixi (above). GCC ≥ 13 is needed for `std::format`; pixi pins 14.
  - Risk to check in Phase 3's e2e test: C++ exceptions or RTTI crossing our own `.so` boundaries, since each module has its own static libstdc++. If that breaks, fall back to linking Common + Util + DLL + LuaBindingsCore + provider into a single `.so`.
- Add `scripts/check_linux_deps.sh`. It fails if `readelf -d` lists any NEEDED outside that allowlist, or any RPATH/RUNPATH not starting with `$ORIGIN`. CI uses it; the CTest `check_deps_rejects_foreign` checks that it rejects.
- README: a short "Building" section covering `pixi run build`/`test`/`package` and the `GAME_DIR` variable for `run`.

## Phase 1b: Windows regression baseline (before any Linux edit) ✅
**Detailed plan: [phase-1b.md](phase-1b.md). Where it disagrees with this sketch, phase-1b.md wins.** It changes the script to `EEex_Main.lua` (EXTERNAL mode), puts `Hardcoded_malloc/free` in the INI, drops the `wintest` env, and moves the Linux e2e run to Phase 3.
The repo has no tests today. Add one end-to-end smoke test that runs on both platforms and passes on unmodified `master` first.
- `tests/il_target.c` is a tiny program with a marker in `.text` (magic bytes, then `&malloc` and `&free`). It writes those three addresses to `target.txt` and exits.
- `tests/fixture/` holds the test configuration and script:
  - `InfinityLoader.ini`: `ExeNames=il_target.exe,il_target`, `LuaPatchMode=EXTERNAL`, `Debug=1`, `LogFile`, and the `Hardcoded_malloc`/`Hardcoded_free` patterns. `run_e2e.py` adds `LuaLibrary=` for the OS it runs on.
  - `InfinityLoader.db`: one marker pattern. Phase 3 adds a `Symbol=` entry.
  - `scripts/EEex_Main.lua` writes the resolved pattern address and `"OK"` to `result.txt`.
- `tests/run_e2e.py` copies the stage and fixture into a temp dir, then runs the loader (under `$WINE` if set) with a timeout. It asserts four things:
  - `result.txt` says OK and its address matches the target's marker;
  - the `Hardcoded_malloc`/`free` values cached in the INI match the target's;
  - the log has no `[!]` lines;
  - a second run passes with the db pattern broken, which proves the cache path.
- **pixi tasks:**
  - `test` runs `run_e2e.py` natively on win-64. Phase 3 adds it to linux-64 (CTest).
  - The default env on linux-64 holds the Wine regression tasks; it already has `python` and `gh`. Wine isn't on conda-forge, so:
    - `setup-wine` downloads a **pinned portable Wine tarball** (Kron4ek Wine-Builds, an exact version) into `build/wine`. It checks the archive's sha256 against a value pinned in `pixi.toml`, and is skipped if `build/wine/bin/wine` already exists. It uses only `curl` + `tar`, both present on the Deck and on ubuntu runners.
    - `test-wine` (`depends-on = ["setup-wine"]`) downloads the latest Windows CI artifact with `gh run download`, then runs `run_e2e.py` with `WINE="${WINE:-build/wine/bin/wine}"` and a throwaway `WINEPREFIX` under `build/`.
    - Usage: `pixi run test-wine`. `$WINE` can override the Wine binary; no Proton or Steam path is hard-coded.
  - *shortcut: Windows binaries aren't built locally on Linux (MSVC v145 + ClangCL don't run under Wine in any practical way); `test-wine` tests the CI-built artifact. Upgrade with clang-cl + xwin if offline Windows builds are ever needed.*
- The Windows CI job builds `il_target.exe` with `cl` and runs `pixi run test` natively. That makes this the regression gate for every later phase; `test-wine` is the local check.
- **Order:** land this phase (pixi + Windows CI + Windows e2e) before Phase 2, so the baseline is green on untouched Windows code.

## Phase 1c: Behavioural test suite (the baseline the port is compared against) ✅
1b proves that one happy path works (EXTERNAL mode, one pattern, the cache). 1c widens that into a suite covering the loader's observable behaviour. The suite runs green on **untouched Windows code**, natively in CI and under Wine on Linux in CI. Phase 3 then runs **the same suite** on native Linux: "the port works" means "the same scenarios pass", minus a short, written list of Windows-only exclusions.
**Detailed plan: [phase-1c.md](phase-1c.md). Where it disagrees with this sketch, phase-1c.md wins.** It replaces `provider`/`expect` with `stage_dirs`/`until`/`xfail`, merges `il_target_crash` into `il_target` (`CommandLineArgs=crash`), folds `gen_lua52_db.py` into `run_e2e.py`, runs the missing-exe scenario under Wine too, and adds white-box unit tests (`tests/unit/`, which `#include` the `.cpp` under test, so there's still no source edit) plus a non-gating OpenCppCoverage measurement.

**Ground rules**
- **No source changes.** Same rule as 1b: the suite tests the code as it is.
  - A scenario that exposes an existing bug is recorded as a known failure, with an issue note. It isn't fixed here, because fixing it would move the baseline.
- **Black-box only.** The tests drive the real `InfinityLoader.exe` against stand-in targets. Internal functions (`decodeByteString`, `handlePatternOperations`, …) are `static`, so they are covered through scenarios, not unit tests. Exporting them would be a source change.
- **Platform-neutral scenarios.**
  - The test body is a Lua script plus fixture files.
  - The script records each check in `result.txt`, one line per check: `PASS <name>` / `FAIL <name>: <detail>`.
  - The Python runner only sets things up and collects results.
  - The same scenario files must work unchanged on Linux in Phase 3. Only the target binary and the Lua library name differ.
- **File-based assertions first.** Under Wine the DLL's output never reaches the log (1b finding), so no scenario may rely on DLL log lines. Only scenarios with `skip = ["wine"]` read the log: the expected failures.

**Harness** (grows out of `tests/run_e2e.py`; don't rewrite it)
- `tests/scenarios/<name>/` holds the scenario's `InfinityLoader.ini`, `.db`, `scripts/`, plus a tiny `scenario.toml`:
  - which target it runs;
  - `runs` (1 or 2, for cache checks);
  - `provider = "Lua52" | "LuaJIT"`. Both build to `LuaProvider.dll`, so the runner copies only the chosen one. The game ships Lua52.
  - `expect = "pass" | "fail"`:
    - `"fail"` names the expected `[!]` log line. The runner watches the log until that line appears, then kills the loader.
    - DLL-side errors wait for a key press by design (`_getch()`, `infinity_loader_dll.cpp:2191`), so "the loader exits" is never required.
    - These scenarios get a short timeout (about 15 s).
  - `allow_log`: regexes for `[!]` lines that are expected in this scenario. Every other `[!]` line still fails it.
  - `skip`: environments it can't run in, e.g. `["wine"]`. This is never a platform allow-list, so Phase 3 runs everything not explicitly skipped.
- `run_e2e.py` runs every scenario, or one with `-k <name>`, in its own temp dir. It prints a results table, scenario × check. The CI job summary shows that table (`$GITHUB_STEP_SUMMARY`).
- Each scenario has a 120 s timeout. A failing scenario keeps its temp dir as the CI artifact `e2e-failures`.

**Targets** (`tests/`, next to the existing `il_target.c`, which stays put; MSVC now, GCC in Phase 3)
- `il_target` (exists): the marker in `.text`, and `&malloc`/`&free`.
- `il_target_lua52`: Lua 5.2.4 compiled in statically with `/MT`, like the game. The source comes from a pinned lua.org tarball through the 1a/1b `FetchContent`-style download, with sha256.
  - A `.text` marker table holds:
    - the address of the global `lua_State*`;
    - pointers to every `lua_*`/`luaL_*` function that `LuaProvider52` resolves.
  - The fixture db is **generated** from that list by `tests/gen_lua52_db.py`: one section per `Hardcoded_lua_*`, with `ADD n, READ QWORD`.
  - The INTERNAL patch site is a few lines of `ml64`: the marker, then `call il_after_lua_init`, a real `E8 rel32`. `writeCallHookProcAfterCall` therefore patches a genuine call, which exercises the AssemblyWriter hook path.
  - `main` creates the state, calls through the patch site, then runs the game-side Lua the scenario asks for.
- `il_target_crash`: writes its marker file, then dereferences null.

**Scenarios** (✓ = 1b already has it)
| Area | Scenarios |
|---|---|
| Lua modes | `external` ✓; `internal` (lua52 target: provider pattern linking, `Main.lua` from the patch hook); `replace-internal` (`EarlyMain.lua` early, then `Main.lua` delayed through the patch site) |
| Patterns | `SINGLE` + cache ✓; `LIST` (multiple hits, `CachedAddresses`); `Operations`: `ADD`, `READ` BYTE/SHORT/DWORD/QWORD, `WRITE` BYTES/…, `PUSH`; `NoCache`; `Unsupported`; `Value`/`Values`; `ExeSwitch` + `ExeSwitchAlias` (global and per-section); `extra_pattern_dbs/*.db`; cache invalidated by a changed exe mtime |
| Lua API (`EEex_*`) | One scenario per group, with assertions written in Lua: memory (`Read*`/`Write*`/`*String`/`Pointer`, `Malloc`/`Free`, `Memset`/`Memcpy`); bit ops; `ToDecimalString`; `JIT*` (assemble, call, read back); `AllocCodePageInternal`; `Enable`/`DisableCodeProtection`, `SetSegmentProtection`; `GetProcAddress`/`LoadLibrary`/`GetLuaLibraryProc`; registry helpers; `RunWithStack`/`RunWithString`; `IterateRegex`; `SelectFromTables`; `GetImageBase`; `GetPatternMap` + writes through `onPatternMapChanged` |
| Scripts/files | `ScriptFolder` + `override/` precedence; `EEZipSupport` (a `.zip` in the game dir and in `dlc/` is extracted into `override/`); `LogFile`; `CommandLineArgs` reach the target |
| Extension DLLs | `EEex_OpenLuaBindings` / `LoadLibrary` of `LuaBindingsCore` and `LuaBindings-v2.7.3.0` against the lua52 target. They load, and a known binding global appears in Lua.
  - `allow_log` accepts the expected `Binding pattern [...] missing` lines: `InitBindingsInternal` looks up hundreds of engine patterns that the stand-in doesn't have. This is a **load smoke test only**: the game structs can't be tested without the game, which is Phase 4's manual run. |
| Expected failures (`skip = ["wine"]`: Wine loses DLL log lines) | missing exe (`ExeNames`), a loader-side failure that exits; unknown `LuaPatchMode`, a pattern that isn't found, missing `ScriptFolder`, which are DLL-side and wait for a key press. Each passes once its `[!]` line is in the log. |
| Crash handler | `il_target_crash` with `AggressiveCrashHandler=1`; the target's CRT can replace the DLL's filter at startup (see `winMainHook`).
  - Windows: `DumpCrashInfo` writes its two `.dmp` files. Check the files, not the log, because the DLL has detached and nulled its streams by then (`KeepCrtStreamsAttached=0`). Try it under Wine too, and skip it there only if it fails.
  - Linux (Phase 3): the backtrace appears in the log. |

**CI**
- The `windows` job runs the whole suite natively, as `pixi run test`.
- A new **`wine` job** on `ubuntu-latest` (`needs: windows`):
  - Download the `-test` artifact with `actions/download-artifact`.
  - `pixi run setup-wine`, then run the suite with `WINE` set.
  - `tests/test_wine.sh` takes `IL_WINTEST_DIR` so it can skip its `gh` download.
  - Install Wine's host libraries with `apt`, as a pinned list in the workflow; Kron4ek builds need the system libraries.
  - Exclusions under Wine are written per scenario (`skip`), never by skipping a failure.
- Both jobs must be green for a PR. The table in the job summary is the baseline record.
- Locally, `pixi run test-wine` stays as it is: the latest CI artifact against the local Wine. `test-wine` also gets `-R <origin>`, so `gh` never asks for a default repo.

**Gate:** every scenario passes, or is a recorded known failure, on windows-native and on Wine in CI. Then `sceptical-validator`. Then the Linux port's Phase 2 starts.

## Phase 2: Portability layer (keeps call-site churn low) ✅
**Detailed plan: [phase-2.md](phase-2.md). Where it disagrees with this sketch, phase-2.md wins.** It includes `platform_linux.h` from `dll_api.h`, makes the MSVC keywords CMake definitions, uses a `PATH_SEP` macro instead of `std::filesystem` joins, trims the shim list to what shared code calls, pulls `getWriteableDirectory`/unzip writing into Phase 2, defers the `.def` replacement, and adds a minimal `linux` CI job. Nothing links after Phase 2; its gate is a compile check plus a portable shim unit test.
- New `InfinityLoaderCommon/headers/common/platform_linux.h`, included from `infinity_loader_common_types.h` under `#ifndef _WIN32`. It provides:
  - Types: `TCHAR=char`, `TEXT(x) x`, `DWORD`/`HANDLE`/`HMODULE`, `__int8..64`, empty `__stdcall`/`__cdecl`/`__fastcall`/`__thiscall`, `ERROR_SUCCESS`.
  - CRT shims: `_countof`, `strcpy_s`, `strncpy_s`, `memcpy_s`, `_vsnprintf_s`, `_stricmp`.
  - 1:1 function shims: `LoadLibrary`→`dlopen`, `GetProcAddress`→`dlsym`, `FreeLibrary`, `VirtualProtect`→`mprotect` (page-aligned, with a PAGE_*↔PROT_* map), `GetLastError`→`errno`, `GetCurrentThreadId`→`syscall(SYS_gettid)` (glibc 2.28 has no `gettid()` wrapper), `MessageBox`→stderr + log.
- `String` already becomes `std::string` when `UNICODE` is not defined (`infinity_loader_common_types.h:17-46`).
- `dll_api.h`: on Linux, `EXPORT` becomes `__attribute__((visibility("default")))`. This replaces `infinity_loader_dll.def`.
- Fix the non-portable token paste `"{}"##str` at `infinity_loader_dll.cpp:45`. Use `"{}" str`, which works on both platforms.
- Hardcoded backslashes (`file_util.cpp:310-328`, `extra_pattern_dbs\\*.db`) become `std::filesystem::path` operators. `_wfopen`→`fopen`.

## Phase 3: Non-1:1 Linux implementations (`#else` branches in place) ✅
**Detailed plan: [phase-3.md](phase-3.md). Where it disagrees with this sketch, phase-3.md wins.** It enters the DLL through an LD_PRELOAD interposer of `__libc_start_main` (not a constructor), preloads `./libInfinityLoaderDLL.so` (game paths have spaces), reads sections and `.symtab` from `/proc/self/exe`, doesn't cache values outside the image, tries LuaBindings with a stop rule, and adds non-gating gcov coverage.
| Area | File(s) | Linux replacement |
|---|---|---|
| Launch and inject | `InfinityLoader/source/InfinityLoader/infinity_loader.cpp` | Set up shared state, `fork`, then `execv` the game with `LD_PRELOAD=<dir>/libInfinityLoaderDLL.so` and `IL_SHARED_FD=<fd>`; the parent waits with `waitpid`. Skip the msvcp version check and the Wine detection. |
| Shared memory | `InfinityLoaderCommon/.../shared_state_mapped_memory.cpp` | `memfd_create` + `mmap`, and clear CLOEXEC so the fd survives exec. The stdio "handles" become fds 0/1/2. |
| DLL entry | `InfinityLoaderDLL/.../infinity_loader_dll.cpp` (`Init`, ~:2174) | An `__attribute__((constructor))` reads `IL_SHARED_FD`, unsets `LD_PRELOAD`, and calls the existing `Init`. It runs before `main`, so on Linux the `Hardcoded_WinMainPatchLocation` hook isn't needed. |
| Image / `.text` | `shared_state.cpp:161-168, 532-546`, `protection_util.cpp:162-172` | `dl_iterate_phdr`, first object (the main exe): base = `dlpi_addr`, `.text` = the executable PT_LOAD segment. `EnumProcessModules` → also `dl_iterate_phdr`. |
| AllocateNear | `infinity_loader_common.cpp:781` | `mmap` with hint addresses within ±2 GB of the image, using `MAP_FIXED_NOREPLACE`. |
| Pattern cache | `ini_util.cpp` (`CachedAddress(es)`) | On Linux, store addresses relative to the image base, because a PIE loads at a different base each run. The Windows format is unchanged. |
| `Symbol=` key | `ini_util.cpp` (pattern section parsing, ~:504-710) | A new key that resolves from a `.symtab` map built once from `/proc/self/exe` (`Elf64_Shdr`/`Elf64_Sym` + `abi::__cxa_demangle`). It applies before `Operations=`, so existing `ADD`/`READ` operations still compose with it. |
| INI files | `infinity_loader_common.cpp:627-701` (the `GetINI*`/`SetINI*` wrappers), `infinity_loader_dll.cpp:199` | A small portable INI reader/writer behind the existing wrappers: case-insensitive keys, `;` comments, section names, write-back. Windows keeps the Win32 profile API. |
| Console | `infinity_loader.cpp` (hide/show console), `infinity_loader_dll.cpp:1313,1359`, `infinity_loader_common.cpp:447-499` | No-ops; stdio is inherited. `_getch` → `getchar`. |
| Crash handler | `InfinityLoaderUtil/.../crash_handler.cpp`, the `__try` blocks | `sigaction` for SEGV/BUS/ILL/FPE, then `backtrace_symbols_fd` into the log. `DumpCrashInfo` takes a `void*` context. No minidump. |
| Function tables | `RtlAddFunctionTable`/`RtlLookupFunctionEntry` Lua exports (`infinity_loader_dll.cpp:846,856`) | Return "unsupported" on Linux. *shortcut: JIT'd hooks have no unwind info; add `__register_frame` if exceptions must cross hooks.* |
| AssemblyWriter | `InfinityLoaderCommon/.../assembly_writer.cpp:44-173` | A SysV branch: argument registers rdi, rsi, rdx, rcx, r8, r9; no shadow space; rsi and rdi added to the volatile set. This also covers callers such as `writeCallHookProcAfterCall` (`infinity_loader_dll.cpp:1934-1958`). |
| Lua providers | `LuaProvider52/.../lua_provider.cpp:47-90`, `LuaJITProvider/.../lua_provider.cpp` | Covered by the shims. Check `lua_implementation_x64.h` struct copies against the Linux Lua 5.2 build (`errorJmp` is a `jmp_buf` wrapper). |

**Handoff from Phase 2** (details: [phase-2.md](phase-2.md) step 9): the INI reader provides `GetPrivateProfileString`/`WritePrivateProfileString`/`GetPrivateProfileSectionNames` under their Win32 names (`template_functions.h` calls them directly); on Linux a `HANDLE` holds an fd; `InitBindings`/`OpenBindings` need `extern "C"` once they are `dlsym`'d; Phase 2's residual compile errors are this phase's entry list.

**Self-checks (CTest, run in CI):**
1. The 1c unit tests (`tests/unit/`), including the INI golden table (`tests/unit/ini_test.cpp`) that the portable reader must match, and a SysV expectation next to the Win64 bytes in `assembly_writer_test`.
2. **The Phase 1c suite, run natively on Linux.** The scenarios are the same, with GCC builds of the targets (`.text` marker via GAS) and `libluajit-5.1.so.2`. Phase 3 adds:
   - a `Symbol=` scenario;
   - checks that the `internal`/`replace-internal` hooks go through the AssemblyWriter SysV path.

   The crash scenario runs here with its Linux expectation (a backtrace in the log), and so do the `skip = ["wine"]` scenarios. Windows-only exclusion: the console behaviour (attach/detach, hidden console). Every other scenario that differs from the Windows baseline is a port bug.

**Gate:** the Linux suite matches the Windows baseline table (Phase 1c) except for the written exclusions, then `sceptical-validator`.

## Phase 4: EEex and LuaBindings on the Linux ELF ✅
**Detailed plan: [phase-4.md](phase-4.md). Where it disagrees with this sketch, phase-4.md wins.** Linux reads its own `InfinityLoaderLinux.ini`/`.db` (no shared db), `__thiscall` becomes a CMake definition, layouts are locked by a committed `static_assert` TU checked against the ELF's `operator new` sizes and `_ZTV` slots, the debug window draws inside the game window through a hook on its single `SDL_GL_SwapWindow` call, and the game gate proves that the stack loads (EEex's Lua SysV port is EEex-repo work).
- **Generator input:** reuse `Core-Shared-Files/generate_bindings/in/Baldur-v2.7.3.0.h` (see Phase 0). Add `fixup_linux.py` and `packing_linux.txt`, which drops the MSVC RTTI/CRT packs.
- **Layout check:** add `tests/layout_check.py`. For each of about 30 hot structs it picks a field, disassembles a `.symtab` accessor (e.g. `CGameSprite::GetActiveStats`) with `objdump`, and compares the offsets against `offsetof` values dumped from a small GCC-compiled TU built from the generated header. It runs locally against the games in `/mnt/modbox/...`; it is not a CI test, because the game binaries can't go into CI.
- **`scripts/generate_bindings/generate_bindings.py`:** add an `-abi=itanium` flag that:
  - makes vtables Itanium (two destructor slots, offset-to-top/RTTI prefix) instead of the single MSVC deleting destructor;
  - stops emitting `__thiscall`;
  - stops rewriting hidden struct-return pointers as explicit arguments (`engine_lua_wrappers.txt` gets a Linux variant where needed).
  Add `RUN_GENERATE_HEADER.sh` next to each `.bat`.
- **Generated output:** goes into sibling `*_generated_linux` dirs inside the existing projects (for example `LuaBindings-v2.7.3.0/headers/LuaBindings-v2.7.3.0_generated_linux/`). They are gitignored: `pixi run configure` generates them. CMake picks the Linux dirs; the vcxproj is untouched.
- **ExeNames:** the shipped Linux `InfinityLoader.ini` (EEex repo) gets `ExeNames=baldursgate,baldursgateii,icewinddale`; this repo ships no INI (moved from Phase 3).
- **Prelude:** guard `<d3dx9.h>` and `<mbstring.h>` (`prelude_eeex.txt`) with `#ifdef _WIN32`. Re-check the `CGameSprite::MakeLocal` reimplementation for `long`.
- **EEex-Core-Shared-Files Linux branches:**
  - `profiler_assembly.asm` → a new `profiler_assembly.S` in GAS that saves the SysV volatile set. `profiler.cpp:388` reads `rdi`.
  - `time_util.cpp`: `clock_gettime`, and the refresh rate from `p_SDL_GetCurrentDisplayMode` (added as a pattern).
  - `util.cpp` `getStackBase` → `pthread_getattr_np`.
  - `uncap_fps.cpp`: `#ifdef` out the DX9 VSync branch.
  - `EEex.cpp`: `Override_crashHandler` uses the signal context; `_mbsicmp` → `strcasecmp`.
  - `debug_window.cpp`: vendor `imgui_impl_sdl2` and `imgui_impl_opengl3` into `lib_source/ImGui` and `lib_headers/imgui`. SDL2 is static in the game, so the backend has to call it through `Symbol=`-resolved pointers. Build the backend against a small header that redirects its `SDL_*` calls to `p_SDL_*`. GL comes from `dlsym` on the libGL the game loads.
  - `getMemberPtr` (`main.cpp:19-22`) already works for non-virtual functions on Itanium; add a `static_assert`/comment.
- **Linux db:** `scripts/generate_linux_db.py <game-elf> <windows-db>` emits a `Symbol=` section for every Windows db name that matches a demangled `.symtab` name, including `Hardcoded_lua*` and `Hardcoded_SDL*`. It reports the names left unmatched (the `Data-*` hook sites) so they can be ported by hand.
- **Outside this repo:** the `.db` hook-site byte patterns and EEex's Lua-side asmtk hook strings (Win64 registers and shadow space) live in the Bubb13/EEex repo. They need a matching SysV port there; EEex won't run on Linux without it.
- v2.6.6.0 and PSTEE stay Windows-only: no Linux binaries of those versions are installed.
- **Gate:** `sceptical-validator`, then a manual game run.

## Phase 5: GitHub workflow `.github/workflows/build.yml`
The workflow only calls pixi tasks, so CI and local builds stay identical.
- **Triggers:** push to `master`, pull requests, `workflow_dispatch`, tags `v*`.
- **Job `windows`** (`windows-2025-vs2026`): already delivered by Phase 1b (build, `pixi run test`, and both artifacts). Phase 5 adds only the `v*` tag trigger.
  - Set up MSVC with `ilammy/msvc-dev-cmd`. MSVC isn't on conda, so it comes from the runner.
  - Install pixi with `prefix-dev/setup-pixi` (`cache: true`).
  - `pixi run package`. On win-64 this task:
    - builds LuaJIT with `LuaJIT/src/msvcbuild.bat`. `BUILD_x64.bat` hardcodes a VS 2022 path, so the task doesn't use it.
    - runs `msbuild Deploy/Deploy.vcxproj /p:Configuration=Release /p:Platform=x64 /p:SolutionDir=<root>\` with `DEPLOY_DIRECTORY=build/stage`, which reuses the existing `COPY_TO_GAME.ps1` layout (`EEex/loader/…`, `pdb/…`).
    - zips the stage into `dist/InfinityLoader-windows-x64.zip` and `-pdb.zip`.
  - If the runner lacks toolset v145, pass `/p:PlatformToolset=v143`. ClangCL needs the VS LLVM component, which the runner image already ships.
  - `pixi run test` runs the native e2e test, which is the Windows regression gate. Also upload the stage together with `il_target.exe` as the `InfinityLoader-windows-x64-test` artifact for `test-wine`.
- **Job `linux`** (`ubuntu-latest`; no container, because pixi provides the sysroot and toolchain):
  - Install pixi with `setup-pixi`, then `pixi run test` and `pixi run check-deps`.
  - `pixi run package` writes `dist/InfinityLoader-linux-x64.tar.gz` in the `EEex/loader/` layout. A tarball keeps the exec bits and `.so` symlinks.
- **Job `release`** (only on `v*` tags; needs both jobs): download the artifacts, then `TAG=$GITHUB_REF_NAME pixi run publish`, using `GH_TOKEN` from `secrets.GITHUB_TOKEN` and `contents: write` permission.
- Each job uploads its archive with `actions/upload-artifact` on every run, so pull requests get downloadable builds.

## Critical files
- **New:**
  - `pixi.toml`, `pixi.lock`
  - `CMakeLists.txt`
  - `InfinityLoaderCommon/headers/common/platform_linux.h`
  - `scripts/check_linux_deps.sh`
  - `scripts/generate_linux_db.py`
  - `tests/il_target.c`, `tests/fixture/` (now `tests/scenarios/external/`), `tests/run_e2e.py`, CTest
  - Phase 3 as built: `tests/il_patch_site.S`, `tests/il_log_site.S`, `tests/scenarios/symbol/` (phase-3.md "As built").
  - Phase 1c: `tests/scenarios/<name>/`, `tests/il_target_lua52.c` + its `ml64` patch site (`tests/il_patch_site.asm`), `tests/build_targets.py`, `tests/unit/`. Workflow job `wine`. As built: no `il_target_crash.c` (`il_target crash`) and no `gen_lua52_db.py` (in `run_e2e.py`).
  - `EEex-Core-Shared-Files/source/profiler_assembly.S`
  - `.github/workflows/build.yml`
  - `*_generated_linux/` dirs
- **Edited (`#else` branches only):**
  - `infinity_loader.cpp`
  - `infinity_loader_dll.cpp`
  - `infinity_loader_common.cpp`
  - `shared_state*.cpp`
  - `assembly_writer.cpp`
  - `protection_util.cpp`
  - `ini_util.cpp`
  - `file_util.cpp`
  - `crash_handler.cpp`
  - `dll_api.h`
  - `infinity_loader_common_types.h`
  - the EEex-Core files listed above
  - `generate_bindings.py`
  - `README.md`

## Verification
1. **Linux local** (Steam Deck): `pixi run test` runs the Phase 1c suite natively. It must match the Windows baseline table, apart from the written exclusions.
2. `pixi run check-deps`: every ELF NEEDs only glibc, `libgcc_s` or our own libs, and every RPATH/RUNPATH starts with `$ORIGIN`.
3. **Windows:**
   - The CI build of Deploy succeeds, and the Phase 1c suite passes natively (`windows` job) and under Wine (`wine` job).
   - Locally, `pixi run test-wine` passes against the CI artifact. Run it once on the baseline commit and again after each phase.
   - The zip layout matches the existing `EEex/loader` deploy layout.
4. **CI:** push a test tag `v0.0.0-test` to a fork; the release gets both archives.
5. **Symbol resolution on real binaries:** run `pixi run gen-linux-db` against all three games and check the match count is at least 512. Run `scripts/elf_layout_facts.py` against each game (phase-4.md).
6. **Game:** run the loader from `/mnt/modbox/games/bgee/game` (GOG). For IWD:EE, set Steam launch options to `<dir>/InfinityLoader %command%`. Before testing, back up the installed Windows `infinityloader.ini`/`.db`. Modded installs sit on a case-insensitive partition, so Linux reads its own `InfinityLoaderLinux.ini`/`.db` and never touches the Windows files (phase-4.md); `pixi run run` installs and starts the game gate. EEex should load, `EEex_` Lua globals should exist, and the log should be free of errors. A full EEex run also needs the EEex-repo SysV port of the Lua hooks.
