# Phase 3: Non-1:1 Linux implementations (detailed plan)

Parent: [master-plan.md](master-plan.md), section "Phase 3". Where this file disagrees with the master plan's Phase 3 sketch, this file wins. Every such place is listed under "Deviations".

## Context
Phase 2 made the shared code compile with GCC. It left 10 TUs that fail only on the semantic work listed in the master plan's Phase 3 table (Phase 2 "As built" → "Phase 3 entry list").

Phase 3 writes that work as `#else` branches in the existing files, links the core stack on Linux, and runs **the Phase 1c suite natively on Linux**. The port counts as working when the Linux results table matches the Windows baseline table (phase-1c.md "As built"), apart from a short written list of exclusions.

Two decisions were taken with the user while planning:
- **Try LuaBindings in Phase 3.** The `bindings`/`bindings-luajit` scenarios stay in scope, with a time-box (step 7).
- **Add gcov coverage on Linux in Phase 3.** It doesn't gate, mirroring the Windows OpenCppCoverage step (step 9).

## Ground rules
- Unchanged from earlier phases: Linux code goes into `#ifdef _WIN32 / #else` branches in the existing files, nothing moves, and the vcxproj files don't change.
- **Windows behaviour can't change.** Shared lines may only change in ways MSVC preprocesses to the same tokens (the Phase 2 rule). The one exception is a `constexpr uintptr_t base = 0` used as `x + base` in `ini_util.cpp`, which folds away.
- A Windows-only function or block is wrapped whole in `#ifdef _WIN32`. There are no half-compiled bodies and no dead Win32 calls on Linux.
- Each `shortcut:` gets a code comment in the standard form.

## What the code dictates (found while planning)
| Fact | Source | Consequence |
|---|---|---|
| A `constructor` in `infinity_loader_dll.cpp` runs before the dynamic initializers of the DLL TUs linked after it (`ini_util.cpp`, `lua_util.cpp`, `pointers.cpp`, `protection_util.cpp`). GCC also doesn't order it against its own TU's initializers. | CMake glob order; GCC docs | `Init` can't safely run from a constructor. |
| The game imports `__libc_start_main@GLIBC_2.34`. glibc runs the exe's own `init_array` *inside* `__libc_start_main`, after every shared library's initializers. One implementation serves both the 2.34 and the 2.2.5 symbol versions. | `readelf --dyn-syms baldursgate`; glibc `csu/libc-start.c` | **DLL entry = an LD_PRELOAD interposer of `__libc_start_main`.** It calls `Init`, then forwards through `dlsym(RTLD_NEXT)`. This matches Windows, where `Init` runs before the game's CRT starts. |
| `LD_PRELOAD` splits on spaces and colons. The IWD:EE dir is `icewind dale enhanced edition`. On Windows, `LoadLibrary("InfinityLoaderDLL.dll")` loads by bare name from the exe's dir, which is the cwd (InitPaths requires that). | ld.so; `infinity_loader.cpp:110` | `LD_PRELOAD=./libInfinityLoaderDLL.so[:<existing>]` keeps Steam's overlay entries. The DLL strips its own entry in the child. |
| The game's only `signal`/`sigaction` calls install SIGPIPE (`main`) and SIGINT/SIGTERM (SDL), plus OpenSSL UI and libjingle helpers. It installs no SEGV handler. | objdump of BGEE call sites | A `sigaction` crash handler in `Init` stays in place. `AggressiveCrashHandler` has no Linux counterpart, so it is ignored. |
| The game's Lua is `Lua 5.2.4`. | `strings baldursgate` | `il_target_lua52` builds 5.2.4, the same tarball and sha256 as `build_targets.py`. |
| `Rtl*` exports are already under `#if defined(_WIN64)`. | `infinity_loader_dll.cpp:841,1657` | On Linux they are `nil` in Lua, which is the master plan's "unsupported". No edit is needed. |
| `WriteArgImmediate*` is used only by the Windows loader. The Linux hook (`writeCallHookProcAfterCall`) runs after the hooked call has returned, so a SysV caller only expects rax/rdx back. | grep | SysV branch: push/pop rsi+rdi as well, map args 0–3 to rdi/rsi/rdx/rcx, and keep the shadow-space bytes (harmless). The red zone isn't live across the hooked call. |
| Windows targets link with `/DYNAMICBASE:NO`. The Linux games are PIE (ASLR). A `.text` marker holding pointers in a PIE needs load-time relocs in `.text` (TEXTREL). GCC also marks a relocated `section(".text…")` object as **writable**. | `build_targets.py:13`; GCC | The Linux targets are PIE and link with `-Wl,-z,notext`. The marker macro forces `"ax"` flags: `section(".text.il_e2e,\"ax\",@progbits#")` (`#` comments out GCC's own flags). The fallback is a GAS marker. |
| In a PIE, `&malloc` is libc's address. It moves with libc's ASLR, not with the image. | ELF | **The cache stores image-relative values, and values outside the main image aren't cached.** `external/check.py` gets a Linux branch for this. |
| The real db has 848 sections, and each section takes about 8 profile reads (ExeSwitch, Unsupported, Type, Value, NoCache, CachedAddress, Pattern, Operations). | `ini_util.cpp:504-712` | The INI reader parses each file **once**, keyed by path, mtime, size and inode. Re-parsing per call would mean roughly 1 GB of parsing at startup. |
| On Linux the DLL inherits fds 1 and 2, which the loader points at `LogFile`, so DLL log lines reach `il.log`. Under Wine they don't. | 1c as-built | The `api-exports`/`print-replacement` checks skip only on `wine`. Linux gets the stronger checks. |
| The `[InfinityLoader.exe]` tag in `cmdline-logfile/check.py` is a literal in shared `FPrint` strings. | `infinity_loader.cpp` | No change. The 1c note that Phase 3 changes it was wrong. |
| The repo ships no `InfinityLoader.ini`; those live in the EEex repo. | `git ls-files` | The master plan's "ExeNames" row moves to Phase 4 / the EEex repo. |
| `EEexLua_generated.cpp` is one 14 MB TU. `Baldur_generated.h` includes `<d3dx9.h>`/`<mbstring.h>`, uses D3DX COM types, and has 198 `__thiscall` uses. | `LuaBindings-v2.7.3.0/` | The bindings attempt is time-boxed and has a stop rule (step 7). |
| Modded games live on a **case-insensitive** partition (the Deck's `/mnt/modbox` is a case-folding FUSE mount: `INFINITYLOADER.DB` opens `infinityloader.db`). So the Windows and Linux `InfinityLoader.ini`/`.db` in one game dir are **the same file**. | `findmnt`, `ls` | Linux can't reuse the Windows cache keys with a different meaning: an address Linux doesn't cache would leave a stale Windows absolute value that Linux then reads as relative. **Linux gets its own keys:** `CachedOffset`/`CachedOffsets` and `[Auto-Generated] CachedLinuxExeTime`. With separate keys, switching platform invalidates neither cache. One db can serve both platforms, because Windows ignores `Symbol=` (a Phase 4/EEex-repo note). |
| Windows passes `CommandLineArgs` as one string that the child's CRT splits. `execv` needs an argv. | `infinity_loader.cpp:306-320` | Use `wordexp(…, WRDE_NOCMD)`. It also expands `$VAR`, `~` and globs, unlike Windows (`shortcut:`). |

## Deviations from the master plan's Phase 3 sketch
- **DLL entry:** a `__libc_start_main` interposer, not an `__attribute__((constructor))` (see the facts table).
- **LD_PRELOAD** uses `./libInfinityLoaderDLL.so` relative to the cwd (the game dir), not `<dir>/…`, because of spaces in game paths.
- **Image / `.text`:** section headers come from `/proc/self/exe`, not the executable PT_LOAD. This gives the exact `.text` like Windows, plus any name for `SetSegmentProtection`. The base is the first `dl_iterate_phdr` entry (the executable): `dlpi_addr` + lowest PT_LOAD `p_vaddr`.
- **Pattern cache:** besides being base-relative, it **doesn't cache values outside the image** (libc's `malloc`), checked with `dladdr`. It also uses **Linux-only key names** (`CachedOffset(s)`, `CachedLinuxExeTime`), because the INI/db is shared with Windows on a case-insensitive partition.
- **`Symbol=`:** SINGLE type only. It falls back to `dlsym(RTLD_DEFAULT)` for undefined or imported names (for example `Symbol=malloc`, which Phase 4's `Hardcoded_malloc` needs). The resolver lives in Common as one Linux-only export, `FindExeSymbol`, which shares the section reader's single mmap of `/proc/self/exe`.
- **INI reader:** it caches parsed files and writes through a temp file + `rename` (no torn INI/db on a crash).
- **Console:** `InitFPrint` never echoes to a tty on Linux (`shortcut:`). `Pause=1` now `raise(SIGSTOP)`s in the DLL so a debugger can attach. The loader's two pause points don't exist on Linux, because there's no suspended child.
- **Crash handler:** `DumpCrashInfo(int signal)` replaces the master plan's `void*` context: the backtrace is taken in the handler. The loader process installs no handler (`shortcut:`). `AggressiveCrashHandler` is ignored on Linux.
- **Function tables:** no edit (already `_WIN64`-guarded).
- **AssemblyWriter:** arguments 0–3 only, the same range as Win64 (nothing passes 4 or 5).
- **ExeNames row:** out of this repo.
- **Brought forward from Phase 5:** `pixi run check-deps` in the linux CI job. The modules exist now.
- **`loader_test`** stays Windows-only rather than being deleted: the Windows `startGame` is unchanged, so its pins still hold. Only its comment changes.

## Deliverables

### 1. Plan bookkeeping
- Copy this file to `.claude/plans/phase-3.md`.
- In `master-plan.md`: link it under the Phase 3 heading ("phase-3.md wins"), and move the ExeNames row to Phase 4.

### 2. Spike (scratchpad, not committed, about half a day). It settles four assumptions before any source edit.
1. A `__libc_start_main` interposer `.so`, built with the pixi toolchain (sysroot 2.28):
   - it runs after library constructors and before a PIE target's own constructors and `main`;
   - it works for a pixi-built target (`@GLIBC_2.2.5` ref) and for the real `baldursgate` (`@GLIBC_2.34`). For the game, the interposer prints, then `_exit(0)`.
2. The `IL_TEXT` flags trick:
   - `readelf -SlW` shows the marker inside `.text` and the segment still `R E`;
   - the TEXTREL relocs are applied at load;
   - conda's `ld` accepts `-z notext`.
3. `LD_PRELOAD=./lib.so` works from a cwd whose path contains spaces.
4. `g++ -fsyntax-only` of `LuaBindings-v2.7.3.0`, with the CMake flags plus `__thiscall=`: record the error kinds and counts, plus the time and RSS of a `-O2` compile of `EEexLua_generated.cpp`. The result decides step 7.

If 1 or 2 fails, stop and ask. The fallbacks are an `__attribute__((constructor))` in a TU of its own linked last, and a GAS marker.

### 3. InfinityLoaderCommon
- **`platform_linux.h`** gains:
  - declarations of `GetPrivateProfileString`, `WritePrivateProfileString` and `GetPrivateProfileSectionNames` (visibility default, implemented in Common);
  - `ERROR_FILE_NOT_FOUND 2` and `ERROR_MORE_DATA 234`;
  - a 1:1 `CopyFile` (`std::filesystem::copy_file`, overwriting unless `failIfExists`).
- **`shared_state_mapped_memory.cpp`** `#else`:
  - `Create`: `memfd_create("InfinityLoader", 0)`, deliberately without `MFD_CLOEXEC` so the fd survives `exec`, then `ftruncate` and `mmap(MAP_SHARED)`;
  - `CreateFromHandle`: `mmap` the fd, then set `FD_CLOEXEC`;
  - the deleter calls `munmap`;
  - `HANDLE` holds the fd.
- **`shared_state.cpp`**:
  - guard `<dbghelp.h>`/`<psapi.h>`;
  - `#else` branches for `findModuleWithPath`/`findSectionInfo`/the image block in `InitState`:
    - one static read-only mmap of `/proc/self/exe`, kept for the process;
    - `findSectionInfo` walks the section headers;
    - the base comes from `dl_iterate_phdr`;
  - new `EXPORT DWORD FindExeSymbol(const char* name, uintptr_t& out)` (`#ifndef _WIN32`, declared in `infinity_loader_common_api.h`):
    - on first use, builds an `unordered_map` from the defined `STT_FUNC`/`STT_OBJECT` entries of `SHT_SYMTAB`, under both the raw name and `abi::__cxa_demangle`;
    - `dlsym(RTLD_DEFAULT)` is the fallback;
    - thread-safe through a function-local static.
- **`infinity_loader_common.cpp`**:
  - guard `<io.h>`;
  - `InitFPrint`: `#else` → `initFPrintNoConsole()`;
  - `NulCrtStreams`/`BindCrtStreamsToOSHandles` become Windows-only (no Linux callers);
  - **INI reader** `#else`, about 120 lines next to `GetINIStr`:
    - per-path cache of `{stat key, raw lines, sections in first-seen order → {header line, key lines}}` behind a mutex;
    - parse rules: case-insensitive section and key, spaces/tabs trimmed, a trailing `\r` stripped, a matching outer `"…"` or `'…'` pair stripped, `;` lines skipped, the first duplicate wins, a line without `=` is ignored;
    - `GetPrivateProfileString`: copy and truncate. `errno` = 0 when found, `ERROR_FILE_NOT_FOUND` when the file or key is missing, `ERROR_MORE_DATA` when truncated. A NULL key or section sets `EINVAL` (`shortcut:`, unused);
    - `GetPrivateProfileSectionNames`: unique names, double-NUL terminated, returns `size-2` when truncated;
    - `WritePrivateProfileString`: replace the first key line, or append after the section's last key, or append a new section. Then write `<canonical>.tmp` and `rename`. NULL value or key sets `EINVAL` (unused).
  - **`AllocateNear`** `#else`:
    - probe **downward** from the image base in page steps with `mmap(hint, MAP_FIXED_NOREPLACE)`, defining the flag if the 2.28 headers lack it;
    - check the result equals the hint, otherwise `munmap` and continue (kernels before 4.17 treat the flag as a hint);
    - give up past 2 GB.
    - Why downward: the Windows forward probe exists only for `RUNTIME_FUNCTION` offsets, and forward on Linux runs into the brk heap.
- **`assembly_writer.cpp`**:
  - the x64 paths become `_WIN64 || __x86_64__`;
  - `Push`/`PopVolatileRegisters` add `push rsi; push rdi` / `pop rdi; pop rsi` under `#ifndef _WIN32`;
  - `WriteArgImmediate32/64` use the SysV register table under `#ifndef _WIN32`.

### 4. InfinityLoaderUtil `crash_handler.cpp`
- Guard the Windows includes.
- `DumpCrashInfo(EXCEPTION_POINTERS*)` on Windows, `DumpCrashInfo(int signal)` on Linux. `infinity_loader_util_api.h` gets the same `#ifdef`. `exceptionCode` comes from the argument.
- Its private `TEXT("\\")` and `"\\InfinityLoader_Crash_"` become `PATH_SEP` (portable, token-identical).
- Minidumps are `#ifdef _WIN32`. On Linux, `backtrace()` + `backtrace_symbols_fd(…, STDERR_FILENO)` go right after the "Crash detected" line. Stderr is the log, so the log copy made last includes it.
- On Linux the MessageBox text names only the log, not dump files.
- `shortcut:` it isn't async-signal-safe (it allocates and takes locks), just like the Windows filter. Upgrade it if a crash ever deadlocks in malloc.

### 5. InfinityLoaderDLL
- **`infinity_loader_dll.cpp`**:
  - **Linux entry** (`#else`, about 25 lines): `extern "C" EXPORT int __libc_start_main(main, argc, argv, init, fini, rtld_fini, stack_end)`:
    1. If `IL_SHARED_FD` is set:
       - strip the first `LD_PRELOAD` entry (ours), or unset it if that was the only one;
       - `unsetenv("IL_SHARED_FD")`;
       - call `Init(fd)`.
    2. Forward to `dlsym(RTLD_NEXT, "__libc_start_main")`.
  - **`Init` `#else`:**
    - `sigaction` SEGV/BUS/ILL/FPE with `SA_RESETHAND`. The handler is `DumpCrashInfo(sig)`; when it returns, the faulting instruction re-runs into the default action (core dump);
    - then `init()`/`patchExe()`;
    - on error: `Print("Press any key…")` and `getchar()`.
  - **Windows-only:**
    - `unhandledExceptionFilter`, `exceptionFilter`, `disableSetUnhandledExceptionFilter`, `checkDisableSetUnhandledExceptionFilter`;
    - `bindToParentOSHandles`;
    - the `winMainHook`/`logShim*`/`writeReplaceLogFunction` block and its `Hardcoded_WinMainPatchLocation` install in `setUpLuaInitialization`. Linux inherits the game's stderr, so it needs no log redirect;
    - the `GetStdHandle` debug prints in `init`.
  - `attachToConsole`/`detatchFromConsole`: Windows body in `#ifdef`, `#else return ERROR_SUCCESS;`.
  - `init()` pause: after the MessageBox, `#ifndef _WIN32 raise(SIGSTOP)`, with the pid printed first.
  - `initializeLuaBindings`: `lib<name>.so` on Linux (step 7).
- **`ini_util.cpp`**:
  - `#ifndef _WIN32` **`Symbol=`**: in the SINGLE branch, when `Symbol` is set, `FindExeSymbol` replaces the scan, then `Operations` apply as before. A missing symbol logs `[!] … Could not find [%s].Symbol`. `Symbol` with `Type=LIST` is an error.
  - **Cache:** `#ifdef` key macros: `CachedAddress(es)` on Windows, `CachedOffset(s)` on Linux. Both the read and the write use them. A `base` constant is 0 on Windows and `ImageBase()` on Linux:
    - `processINICategoryPatternValue` adds it for the cache keys only (not `Value(s)`);
    - the cache write subtracts it, and on Linux skips writing when any value fails `dladdr(v).dli_fbase == ImageBase()`.
- **`infinity_loader_dll.cpp` `findPatterns`:** the `[Auto-Generated]` time key is `CachedExeTime` on Windows and `CachedLinuxExeTime` on Linux.
- **`protection_util.cpp`:** includes, the lowercase helpers, `processModuleName`, `sectionNameEquals`, `findLoadedModule` and `findSectionInfo` become Windows-only (their only caller is the kernelbase patch). `protection_util.hpp` declarations follow.
- **CMake:** the DLL links `dl` (`dladdr` on glibc 2.28).

### 6. InfinityLoader `infinity_loader.cpp`
- **Windows-only:** console helpers, `writeProcessString`, `patchMainThread`, `startGame`, the msvcp version check, `isRunningUnderWine`, both exception filters, and `main`.
- `init()`: `#ifdef` around the version check and Wine detection (Linux: `protonCompatibility() = false`).
- `checkAutoRedirectToFile`: after `CreateFile` (the Phase 2 shim), `#else` `dup2(fd, 1); dup2(fd, 2); close(fd)` replaces `SetStdHandle` + `BindCrtStreamsToOSHandles`.
- **Linux `startGame`** (about 35 lines):
  - read `CommandLineArgs`, run `wordexp(WRDE_NOCMD)`, `argv = {exeName, words…}`;
  - `setenv("IL_SHARED_FD", fd)`, and `LD_PRELOAD` = `./libInfinityLoaderDLL.so` + `:old`;
  - `fork`. The child calls `prctl(PR_SET_PDEATHSIG, SIGKILL)` (the job object's stand-in), checks `getppid()`, `execv`s, and on failure logs the `[!]` line and `_exit(127)`s;
  - the parent `waitpid`s, retrying on EINTR.
- **Linux `main`:** `init()` → `startGame()` → the same error path (`Print` + `std::cin.get()`).

### 7. LuaBindings attempt (time-box: 1 day after the spike)
- **Compile-level fixes only:**
  - add `__thiscall=` to the CMake compile definitions;
  - `#ifdef _WIN32` around `<d3dx9.h>`/`<mbstring.h>` in **both** `Core-Shared-Files/generate_bindings/in/prelude_luabindings.txt` and the checked-in `Baldur_generated.h`;
  - D3D9 (`IDirect3D*`, `ID3DX*`) appears only because the Windows `Baldur.exe` has a Direct3D 9 renderer. The Linux game has none: it renders with OpenGL through SDL (`NEEDED libGL.so.1`, `SDL_GL_CreateContext`, no Vulkan, no D3D symbols). So nothing is ported to another graphics API:
    - when the header only holds a D3D type as a pointer, an opaque `struct IDirect3DTexture9;`-style forward declaration under `#ifndef _WIN32` is enough. It declares no API, and the field stays 8 bytes;
    - anything more (D3DX functions, `HRESULT`, by-value D3D structs) hits the stop rule. Phase 4 generates the Linux bindings from the Linux binary, where those fields don't exist;
  - `-D__declspec(x)=` as for the providers, if `tolua`/`luaconf` need it;
  - `extern "C" EXPORT` on `InitBindings`/`OpenBindings` in `LuaBindings-Core-Shared-Files/source/main.cpp`, through a local `BINDINGS_EXPORT` macro that is empty on Windows;
  - the `lib<name>.so` load path (step 5).
- If `EEexLua_generated.cpp` is too slow or too large at `-O2`, give that one file `-O1` via `set_source_files_properties` and note it.
- **Stop rule:** if it needs generator or ABI work (`fixup_linux.py`, Itanium vtables, `long`/`wchar_t` layout fixes, any D3D/D3DX declaration beyond an opaque pointer type):
  - stop;
  - put `LuaBindings-v2.7.3.0` back in `IL_UNPORTED`;
  - give `bindings`/`bindings-luajit` `skip = ["linux"]` with the reason;
  - record the error list for Phase 4. Phase 4 then removes the skip.

### 8. Build and test wiring
- **`CMakeLists.txt`:**
  - `IL_UNPORTED` keeps only `EEex-v2.7.3.0`, plus `LuaBindings-v2.7.3.0` if step 7 stopped;
  - test targets go to `build/test`, using one small `il_test_exe()` function that does `add_executable`, the output dir and `patchelf $ORIGIN`:
    - `il_target`: `il_target.c` + `il_patch_site.S` + `il_log_site.S`, PIE, `-Wl,-z,notext`;
    - `il_target_lua52`: `il_target_lua52.c` + Lua 5.2.4 from a `FetchContent` of the pinned lua.org tarball (sha256 `b9e2e4aa…`, as in `build_targets.py`), minus `lua.c`/`luac.c`, `LUA_COMPAT_ALL`, + `il_patch_site.S`;
    - `unit_platform`, `unit_ini`, `unit_ini_util`, `unit_assembly_writer`: same includes and defines as `build_targets.py`, linked to the CMake targets they need. `loader_test` stays Windows-only;
  - CTest: the `unit_platform` test is replaced by **`e2e`** = `Python3 tests/run_e2e.py ${CMAKE_INSTALL_PREFIX}/EEex/loader ${CMAKE_BINARY_DIR}/test`. One table, units included, with xfail handling, as on Windows.
  - option `IL_COVERAGE`: `--coverage` on the IL modules and unit tests. Not on LuaBindings, which is also excluded on Windows; under `IL_COVERAGE` it is `EXCLUDE_FROM_ALL`.
- **`pixi.toml` (linux):**
  - `configure` adds `-DCMAKE_INSTALL_PREFIX=$PIXI_PROJECT_ROOT/build/stage`;
  - `stage` = `rm -rf build/stage && cmake --install build`;
  - `test` depends on `stage`;
  - new `coverage` task:
    - configure `build/cov` (Debug, `IL_COVERAGE=ON`, its own prefix), build, install;
    - copy `build/stage/EEex/loader/v2.7.3.0` in if it exists;
    - run `run_e2e.py`;
    - `gcovr --gcov-executable x86_64-conda-linux-gnu-gcov` with `--filter` on the IL module dirs and `--exclude` for asmjit/asmtk/lib_source/tests, writing a txt summary, a markdown summary and HTML into `build/cov/report`;
  - `gcovr` is added to the linux deps.
- **`tests/il_target.c`:**
  - `IL_TEXT` macro: `__declspec(allocate(".text"))` plus the pragma on Windows, the flags trick on Linux;
  - `<windows.h>` guarded; `image_base` from `&__executable_start` on Linux;
  - Linux-only `void il_sym(void) __asm__("_ZN2il3symEv")` and `sym`/`sym_c` lines in `target.txt`.
- **`tests/il_target_lua52.c`:** `IL_TEXT`.
- **New `tests/il_patch_site.S`, `tests/il_log_site.S`:** GAS SysV twins of the `.asm` files (`sub rsp, 8` for alignment, the same 16-byte magics, a real `E8 rel32`).
- **Scenarios:**
  - new **`symbol`** (`skip = ["windows", "wine"]`, `runs = 2`):
    - `Symbol=il::sym()` (demangled), `Symbol=il_after_lua_init` (C), `Symbol=il::sym()` + `Operations=ADD 1`, `Symbol=malloc` (dlsym fallback);
    - the Lua side EXPECTs each against `target.txt`;
    - `between_runs` breaks the `il::sym()` name, so run 2 can only pass through the image-relative cache, at a new ASLR base;
    - `check.py`: the cached values are `CachedOffset`s (< 2^32), no `CachedAddress` key is written, and `malloc` has no cache entry.
  - `crash/check.py`: on Linux, `InfinityLoader_Crash_0.log` has `Crash detected` and an `il_target(` backtrace frame, and no `.dmp` is expected. Windows and Wine stay as they are.
  - `external/check.py`: on Linux, `Hardcoded_malloc`/`free` have **no** `CachedOffset` (libc, outside the image).
  - `api-exports`, `print-replacement`: `if env != "windows"` → `if env == "wine"`.
  - `winmain-hook`: `skip = ["linux"]` (written console exclusion: Linux inherits the game's stderr, so there is nothing to redirect).
  - `tests/unit/xfail.toml`: add `linux = "same as windows"` to the three `ini_util` xfails.
- **Unit tests:**
  - `ini_test`: add one CRLF case (`"Crlf=value\r\n"` → `value`). It also runs on Windows and Wine, so it stays Win32's truth;
  - `assembly_writer_test`: `#ifdef _WIN32` the expected bytes for push/pop and args, with SysV values in the `#else`:
    - push `50 51 52 41 50 41 51 41 52 41 53 56 57`, pop `5F 5E 41 5B … 58`;
    - imm32 `48 C7 C7/C6/C2/C1`, imm64 `48 BF/BE/BA/B9`;
  - `loader_test.cpp` comment: "Windows-only; delete it if the Windows startGame changes".
- **`run_e2e.py`:**
  - the `kill()` comment covers Linux: PDEATHSIG takes the target down;
  - `hooks.ENV = ENV` after loading a `check.py`, so `between_runs(d)` can choose the cache key names;
  - `IL_E2E_OUT` overrides `build/e2e`, so the suite can run on the case-insensitive partition.
- **Cache-reading `check.py` files** (`external`, `pattern-list`, `cache-mtime`, `extra-dbs`, `pattern-ops`, `symbol`) take their key names from `ENV`: `CachedOffset(s)`/`CachedLinuxExeTime` on Linux.

### 9. CI (`.github/workflows/build.yml`, `linux` job)
- `pixi run test`, which is now the full suite, then `pixi run check-deps`.
- Upload `e2e-failures-linux` on failure.
- A `pixi run coverage` step with `continue-on-error: true`, its markdown summary appended to `$GITHUB_STEP_SUMMARY`, and the `coverage-linux` artifact.
- The header comment is updated to say that Phase 5 adds packaging and the release job.

### 10. Docs
- `README.md`: one line on Linux use. The stage goes flat into the game dir; run `./InfinityLoader` from there.
- `master-plan.md`: tick Phase 3, and move "Edited files" to as-built.
- `phase-3.md` "As built":
  - the spike results;
  - the Linux table next to the 1c Windows table;
  - the exclusions;
  - coverage per module;
  - the bindings outcome.

## Commits (on `linux-port`, using the `commit` skill)
1. `docs(plan): add detailed Phase 3 plan`, for step 1.
2. `port: shared memory, image and INI on Linux`. This covers step 3 plus the unit-test wiring and the `ini_test`/`assembly_writer_test` changes.
   - Check: `unit/*` rows are green on Linux, and Windows CI is unchanged.
3. `port: launch, inject and crash on Linux`. This covers steps 4–6, the targets and the scenarios.
   - Check: the full Linux suite, and Windows plus Wine CI.
4. `port: build LuaBindings on Linux`, or `test: skip the bindings scenarios on Linux until Phase 4`, for step 7.
5. `ci: run the Linux suite, check-deps and coverage`, for step 9.
6. `docs(plan): record Phase 3 as built`, after the gate.

## Gate (verification)
1. **Linux, `pixi run test`** (Deck and CI):
   - every scenario and unit row is PASS or XFAIL, except the written exclusions: `winmain-hook` (console), `unit/loader` (Windows launch code), and `bindings*` only if step 7 stopped. The new `symbol` scenario is added;
   - the table is compared row by row with the 1c Windows table in the as-built notes. Any other difference is a port bug.
2. **Case-insensitive partition** (the Deck, once): `IL_E2E_OUT=/mnt/modbox/<scratch>/e2e pixi run test` gives the same table. This covers FUSE `rename`, the `/proc/self/exe` mmap and `LD_PRELOAD` from that mount.
3. **`pixi run check-deps`:** every staged ELF NEEDs only glibc, `libgcc_s` or our own libs, and has a `$ORIGIN` RUNPATH.
4. **The gate bites** (local throwaway edits, each must give FAIL):
   - write the cache absolute → `external`/`symbol` run 2;
   - write Linux values under `CachedAddress` → `symbol/check.py`;
   - drop the `sigaction` install → `crash`;
   - make the INI reader last-wins → `unit/ini`;
   - flip one SysV byte → `unit/assembly_writer`;
   - drop the `LD_PRELOAD` strip and check `/proc/<pid>/environ` of the target. Done by hand once; not a test.
5. **Windows:** CI `windows` and `wine` green, with the 1c table unchanged, and `git diff master -- '*.vcxproj'` empty.
6. **Coverage:** the `coverage-linux` artifact exists, and the per-module numbers are in as-built. Not a gate.
7. **`sceptical-validator`** until PASS, then the as-built notes.

## Risks
- **`__libc_start_main` interposition:**
  - the tests only exercise the `@GLIBC_2.2.5` path, because the pixi targets are built against sysroot 2.28. The spike runs the real game once to cover `@GLIBC_2.34`;
  - a launcher that `exec`s a wrapper only reaches the wrapper (relevant to Steam; Phase 4/5 concern).
- **TEXTREL:** hosts that enforce SELinux `execmod` would refuse the test targets. This is test-only; the Deck and ubuntu runners allow it.
- **Static libstdc++ in every module:** LuaJIT errors unwind through DLL frames using the shared `libgcc_s`. The `api-lua` error paths and `replace-internal` cover this. If it breaks, the master plan's fallback is a single `.so`.
- **`EEexLua_generated.cpp` (14 MB):** compile time and RAM on the 16 GB runner and the Deck. Mitigations: `-O1` for that file, or the stop rule.
- **Lua 5.2 struct copies** (`lua_implementation_x64.h`) against GCC-built 5.2.4: `internal` fails if they don't match. That would be a finding to fix in the provider's Linux layout, not in the test.
- **gcov:** processes that are killed (`until`) or crash write no `.gcda`, so DLL coverage is under-counted in those scenarios. Record it; don't fix it.
- **Pause:** `raise(SIGSTOP)` hangs a test that sets `Pause=1`. No scenario does.

## Not in Phase 3 (deliberately)
- EEex-v2.7.3.0 and the EEex-Core Linux branches (Phase 4).
- The shipped Linux INI and `ExeNames` (EEex repo).
- The `run` pixi task and Steam `%command%` argv handling (Phase 4 game run).
- A crash handler in the loader process.
- `AggressiveCrashHandler` on Linux.
- Console echo to a tty.
- SysV args 4 and 5.
- Profile-API NULL-key/section forms.
- Packaging and release (Phase 5).

## As built
Commits: `060a3ab` (port), `6966d72` (bindings skip), `b7deafa` (ci), then the validator follow-ups and these notes. Then `bd42b4d` (refuse ambiguous `Symbol=` names). CI run 47429849947 on `bd42b4d`: `windows`, `linux` and `wine` green (the Windows/Wine tables weren't diffed row by row against 1c).

**Spike (step 2)**
1. `__libc_start_main` interposer. Order: preload constructors → interposer → target constructors → `main`. It works on a pixi PIE (`@GLIBC_2.2.5`) and on the real `baldursgate` (`@GLIBC_2.34`).
2. `IL_TEXT`: the marker sits in `.text` (`AX`), the segment stays `R E`, `DT_TEXTREL` is set, and the relocs are applied at load. Conda's `ld` accepts `-z notext`.
3. `LD_PRELOAD=./lib.so` works from a cwd with spaces. An absolute path with spaces is split by ld.so (confirmed).
4. LuaBindings: `-fsyntax-only` of `EEexLua_generated.cpp` takes 105 s. It still fails with empty `d3dx9.h`/`mbstring.h`, `__thiscall=` and `GLEW_NO_GLU`, giving **2873 errors**:
   - 817 `offsetof` over template types with commas (`offsetoftype`);
   - by-value Win32 types: `tagBITMAPINFOHEADER`, `tagRGBQUAD`, `tagPOINT`, `tagRECT`, `tagSIZE`, `_GUID`, `HRESULT`, `LRESULT`, `BOOL`, `INT`, `HWND__`/`HDC__`/`HGLRC__`;
   - by-value D3D9 types (`_D3DPRESENT_PARAMETERS_`, `_D3DFORMAT`, …) and D3DX functions;
   - `_iobuf`, `_SETJMP_FLOAT128`, and `#error "x64-only"` (the `_WIN64` check in `Baldur_lua_generated.h`).

   **This hits the stop rule.** `LuaBindings-v2.7.3.0` stays in `IL_UNPORTED`, `bindings`/`bindings-luajit` are `skip = ["linux"]`, and none of step 7's compile-level edits were made. This error list is Phase 4's input. Only the DLL's `lib<name>.so` load path landed.

**Gate results**
- **Linux `pixi run test`** (CTest `e2e` plus `check_deps_rejects_foreign`): **30 PASS, 1 XFAIL, 3 SKIP**.
  - The XFAIL is `unit/ini_util`, with the same 3 xfails as Windows.
  - The SKIPs are the written exclusions: `winmain-hook`, `bindings` and `bindings-luajit`. `unit/loader` isn't built on Linux.
  - Every other row of the 1c Windows table passes, and `symbol` (4 checks) is new.
- **Case-insensitive partition** (`IL_E2E_OUT=/mnt/modbox/…`): the same table. That FUSE mount *lowercases* names it creates, so `zip-support/check.py` now compares names case-insensitively.
- **`pixi run check-deps`:** OK, 8 ELFs.
- **Gate bites.** Each throwaway edit made its rows FAIL:
  - absolute cache (both `cacheBase()=0` and only the write absolute) → `external`, `symbol`;
  - Linux values under `CachedAddress` → `symbol`;
  - no `sigaction` → `crash`;
  - last-wins INI → `unit/ini`;
  - one SysV byte → `unit/assembly_writer`.
- **`LD_PRELOAD` strip.** The plan's `/proc/<pid>/environ` check can't work, because it shows the exec-time environment. Instead the target was `bash -c env`: its child saw only the pre-existing `LD_PRELOAD` and no `IL_SHARED_FD`.
- `git diff master -- '*.vcxproj'` is empty.
- `sceptical-validator`: PASS.
- **Coverage** (`pixi run coverage`, not a gate): **49.9 % lines** (3513/7041), 61.7 % functions.

  | Module | Lines |
  |---|---|
  | DLL `infinity_loader_dll.cpp` | 88 % |
  | `ini_util.cpp` | 93 % |
  | Common `infinity_loader_common.cpp` | 81 % |
  | `shared_state.cpp` | 84 % |
  | `assembly_writer.cpp` | 83 % |
  | loader | 83 % |
  | `crash_handler.cpp` | 0 % |
  | LuaBindingsCore | 0 % |
  | providers | 0 % |

  The 0 % rows are expected: a crashed process writes no `.gcda`, LuaBindingsCore only runs with bindings, and the providers' gcov line data mostly lands in macro-expanded headers.

**Differences from the plan above**
- **`malloc`/`free` are in-image on the test target.** With `-z notext`, ld gives the functions the marker points at a canonical PLT entry, so il_target's `&malloc` is in its own image.
  - `external/check.py` on Linux therefore expects image-relative `CachedOffset`s, compared at run 2's new base.
  - The out-of-image case moved to the `symbol` scenario: `Symbol=fclose` (libc's address through the GOT) must stay uncached.
- **Cache keys** live in `ini_util.hpp`: `CACHED_EXE_TIME_KEY` and `CACHED_ADDRESS(ES)_KEY`.
- **`api-exports`:** its hand-written JIT stub picks SysV registers when `package.config` says `/`.
- **`unit/ini_util` on Linux** checks "not cached" for its fake `.text`, because the unit's shared state has `ImageBase()` 0. e2e covers the in-image cache path.
- **Build fixes:**
  - every module links `dl` through `il_module`;
  - the DLL also links `rt` (asmjit's `shm_open` on glibc 2.28);
  - the project enables `ASM`;
  - `platform_linux.h` gains `FALSE`/`TRUE`, `FILE_SHARE_READ` and `GetCurrentProcess`;
  - `LuaBindingsCore` compiles and is staged.
- **`run_e2e.py`:**
  - it passes `hooks.ENV` to the `check.py` files;
  - `IL_E2E_OUT` sets the output dir, and `OUT` is absolute;
  - the coverage run writes to `build/cov/e2e`.
- **The loader fails loudly** when `libInfinityLoaderDLL.so` isn't in the working folder. ld.so would only warn, and the game would run unpatched.
- **The pixi `coverage` task** doesn't copy bindings, because there are none on Linux.
- **Commits:** one port commit instead of the planned two. The changes interleave in `CMakeLists.txt` and `platform_linux.h`.

- **Ambiguous `Symbol=` names** (`bd42b4d`): a demangled name with more than one address (e.g. D0 deleting vs D1 complete destructor) is refused; use the mangled name. The real `baldursgate` has 1374 such names, so Phase 4's `generate_linux_db.py` must emit mangled names for them. Tested in `unit/ini_util`.

**Open, for Phase 4/5**
- Run Windows and Wine CI on this branch.
- Generate Linux bindings, starting from the error list above.
- Recorded `shortcut:`s, each with when to upgrade it: `wordexp` expansion, INI reader edge cases, no upward `AllocateNear` fallback, a stripped game giving only `dlsym` exports, a crash handler that isn't async-signal-safe and has no alternate stack, and no crash handler in the loader process.

