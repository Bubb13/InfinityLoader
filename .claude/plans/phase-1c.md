# Phase 1c: Behavioural test suite (detailed plan)

Parent: [master-plan.md](master-plan.md), section "Phase 1c". Where it disagrees with the master plan's 1c sketch, this file wins; "Deviations" below lists every place it does.

## Context
1b proved one happy path: EXTERNAL mode, one pattern, the cache. Phases 2–4 rewrite large parts of the loader for Linux. "The port works" needs a written definition before any Linux edit lands: **the same scenario suite passes**. 1c builds that suite and proves it green on **untouched Windows code**, natively in CI and under Wine in CI. Phase 3 then runs the same scenario files natively on Linux.

**Ground rules** (unchanged from the master plan):
- No file under any project's `source/`/`headers/` changes. A scenario that exposes a bug becomes an `xfail` with a note; it isn't fixed here.
- Two layers, both without source edits:
  - **black-box scenarios**: the real `InfinityLoader.exe` driving stand-in targets;
  - **white-box unit tests** for pure logic: a test file `#include`s the `.cpp` under test, which reaches its `static` functions without touching them.
- **Coverage is measured, not guessed.** The baseline records per-module line coverage, so the gaps are written down.
- Scenario bodies are Lua + fixture files, platform-neutral.
- File-based assertions. Only `skip = ["wine"]` scenarios read DLL log lines.

## What the code dictates (facts found while planning)
| Fact | Source | Consequence |
|---|---|---|
| INTERNAL mode takes `L` from `[Hardcoded_InternalLuaState]` (INI) and **dereferences** it at hook time; the hook is `writeCallHookProcAfterCall` on `[Hardcoded_InternalPatchLocation]` (INI), which must point at a real `E8 rel32`. `luaL_openlibs` is **not** called in INTERNAL mode. | `infinity_loader_dll.cpp:1838-1845, 1569-1580, 1934-1981` | The lua52 target owns its state, calls `luaL_openlibs`, and stores `&g_L` in its marker table. The patch site is asm (ml64). |
| LuaProvider52 in INTERNAL mode resolves all 59 `Hardcoded_lua_*`/`luaL_*` from **db** patterns (`findPatterns` scans db sections only). | `LuaProvider52/.../lua_provider.cpp:42-160` | The lua52 db sections are generated from the target's function table. |
| LuaProvider52 reimplements Lua internals against a fixed struct layout (`lua_implementation_x64.h`, Lua 5.2.4). | `LuaProvider52/header/...` | The stand-in links **stock Lua 5.2.4** (`-DLUA_COMPAT_ALL`, like the stock makefile). A layout mismatch is a finding, not a fix. |
| REPLACE_INTERNAL_WITH_EXTERNAL: `EarlyMain.lua` runs at Init on the external state; `Main.lua` runs from the patch-site hook (`delayedMainCall`). | `:1898-1903, 2013-2016, 1928-1932` | Ordering is checkable with a file the target writes just before its patch call. |
| Sections starting with `!` are skipped by the db scan. `ExeSwitch=1` redirects to `[!ExeSwitch-<exe>-<name>]`; `<exe>` is the `ExeNames` entry (`il_target.exe` / `il_target`), after the global then per-section `ExeSwitchAlias`. | `infinity_loader_dll.cpp:243-246`, `ini_util.cpp:496-532` | A global alias `il_target.exe:tgt,il_target:tgt` makes ExeSwitch scenarios platform-neutral. |
| `Value`/`Values` short-circuit everything; cached values skip `Operations`; `NoCache` disables both read and write of the cache; LIST cache is `CachedAddresses=a,b,c`. Cache validity = exe mtime (ms) in `[Auto-Generated] CachedExeTime` (INI). | `ini_util.cpp:561-710`, `infinity_loader_dll.cpp:263-301` | A `WRITE` op only runs on a real scan, so the ops scenario uses `NoCache=1` with 2 runs. |
| LIST rescans with `findByteList(curAddress, sectionSize, …)`: the size isn't reduced after advancing, so it can read past `.text`. | `ini_util.cpp:662` | The LIST scenario places one extra copy of its magic outside `.text`. Expected: 3 hits. If it gets 4, that's an `xfail` with this note. |
| GetPatternMap LIST entries are tables: `[0]` = count, `[1..n]` = addresses. | `:1155-1200` | Lua assertions use that shape. |
| `[General].ExeNames` failure is printed **before** `LogFile` redirection, and the loader then exits on `std::cin.get()` (EOF on `DEVNULL`). | `infinity_loader.cpp:572-620`, `infinity_loader_common.cpp:738-762` | That scenario captures stdout. It's loader-side, so it runs under Wine too (the master plan skipped it there). |
| `DumpCrashInfo` writes `InfinityLoader_Crash/InfinityLoader_Crash_0_{big,small}.dmp` and copies the log to `…_0.log` **last**, then shows an `MB_SYSTEMMODAL` MessageBox (blocks). | `crash_handler.cpp:60-267` | The crash scenario waits for `…_0.log`, then kills. |
| `EEex_InitializeLuaBindings`/`OpenLuaBindings(name, cb)` load `<cwd>\<name>.dll`, call `InitBindings` (which logs `[!] … Binding pattern [...] missing` for every engine pattern absent) and `OpenBindings`; `cb` runs via `runCallback` once. | `infinity_loader_dll.cpp:448-475, 705-750`, `lua_bindings_core.cpp:205-224, 336-395` | Bindings scenario: lua52 target, INTERNAL, `allow_log` for those lines. |
| `MessageBoxInternal` blocks; Lua errors inside scripts are swallowed by `luaCallProtected` (log only). | `:699-703`, `lua_util.cpp:46-65` | Never call MessageBoxInternal. Every script ends with `done()`; a missing `DONE` line means the script died. |

## Deviations from the master plan's 1c sketch
- `provider = …` → **`stage_dirs`** (stage subdirs copied flat). It also covers `v2.7.3.0/` for the bindings scenario.
- `expect = "pass" | "fail"` → **`until`** conditions (`log:<regex>`, `file:<path>`) plus **`xfail`**. "Expected failure" is just a scenario whose `until` names its `[!]` line.
- **`il_target_crash` is merged into `il_target`**: `CommandLineArgs=crash` makes it null-deref after writing `target.txt`. One fewer target, and the crash scenario also proves `CommandLineArgs`.
- **`tests/gen_lua52_db.py` folds into `run_e2e.py`** (~10 lines): it appends the generated `Hardcoded_lua*` sections to the lua52 scenarios' db copy at setup, so no generated file is committed.
- The missing-exe scenario runs under Wine (loader-side).
- **Adds a unit-test layer and a coverage measurement.** The master plan said "black-box only" because the internals are `static`. Including the `.cpp` in a test file gets around that without a source change.

## Deliverables

### 1. Layout (`git mv` the 1b fixture; nothing else moves)
```
tests/
  il_target.c                 (extended, still MSVC-only until Phase 3)
  il_target_lua52.c           new
  il_lua52_funcs.h            new: X-macro list of the 59 Lua functions LuaProvider52 resolves
  il_patch_site.asm           new: ml64 patch site
  build_targets.py            new: builds both targets (+ downloads Lua 5.2.4)
  run_e2e.py                  reworked
  test_wine.sh                small edits
  unit/
    unit.h                    ~20 lines: CHECK(name, cond) prints PASS/FAIL lines, exit code = failures
    ini_util_test.cpp         #include of InfinityLoaderDLL/.../ini_util.cpp
    ini_test.cpp              INI wrappers against a golden table
    ini_cases.txt             the golden table (shared with Phase 3)
    xfail.toml                expected unit-test failures, per env
    assembly_writer_test.cpp  byte-exact Win64 hook sequence
  scenarios/
    _common/il_check.lua      Lua check helper, copied to every scenario's root
    _base/il_target.ini       Hardcoded_malloc/free (moved out of the 1b fixture INI)
    _base/il_target_lua52.ini Hardcoded_malloc/free/InternalLuaState/InternalPatchLocation
    external/                 ← git mv tests/fixture (1b scenario)
    <name>/{scenario.toml, InfinityLoader.ini, InfinityLoader.db, scripts/, check.py?}
```

### 2. Targets
**`il_target.c`.** Keep the 1b marker's first 32 bytes, so the base INI offsets stay. Extend:
- The marker struct gains `int8_t neg8 = -2`, `int16_t neg16`, `int32_t disp` (a RIP-relative-style displacement back to `magic`), and `uint32_t write_slot`.
- `il_list[3]` in `.text`, each element a 16-byte `"IL-E2E-LIST-1"` magic + index. One more copy of that magic sits in a plain `const` (`.rdata`); `main` prints its address as `list_rdata`, so the linker (`/OPT:REF`) keeps it.
- `main(argc, argv)` writes `target.txt` as `key value` lines: `il_marker`, `malloc`, `free`, `image_base` (`GetModuleHandleA(NULL)`), `write_slot` (read through `volatile`: `il_marker` is `const`, so `/O2` would otherwise print the initializer), `list1..3`, `list_rdata`, and `arg1..n`. If `argv[1] == "crash"`, it then writes through a null pointer.

**`il_target_lua52.c` + `il_patch_site.asm` + `il_lua52_funcs.h`** (~60 lines C, ~15 asm):
- A `.text` marker struct: magic `"IL-E2E-LUA52-1"`, `&g_L`, `&malloc`, `&free`, then one pointer per `X(name)` in `il_lua52_funcs.h`.
- `main`:
  1. `g_L = luaL_newstate(); luaL_openlibs(g_L);`
  2. Set the Lua global `il_target_global = 42`.
  3. Write `before_patch.txt`.
  4. `r = il_patch_site()`.
  5. Write `target.txt`: `il_marker`, `malloc`, `free`, `after_call_ret r` (proves the hook preserved `rax`), `main_global <value of il_from_main>` (proves the state is shared both ways).
- `il_patch_site PROC` (ml64): `sub rsp, 40`, then `jmp` over a 16-byte magic `"IL-E2E-PATCH-1"`, then `call il_after_lua_init` (returns `12345`), then `add rsp, 40` and `ret`.
  - `[Hardcoded_InternalPatchLocation]` is `Pattern=<magic> E8 ?? ?? ?? ??` with `Operations=ADD 16`, so it lands on the genuine `E8`.
- **Build** (`tests/build_targets.py`, ~40 lines):
  - Lua download: `https://www.lua.org/ftp/lua-5.2.4.tar.gz`, sha256 pinned (verify at implementation). Reuse `download()` from `scripts/windows_ci_prereqs.py` by importing it, not copying it. That script does its work at module level, so first wrap its last three lines in `if __name__ == "__main__":`; otherwise the import rebuilds zlib, overwrites the tracked `lib/x64` libs and needs admin. Extract to `build/test/lua-5.2.4`, skipped if present.
  - `cl /O2 /MT /DLUA_COMPAT_ALL` builds Lua `src/*.c` minus `lua.c`/`luac.c`; `ml64` builds the asm; then link with `/SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup /DYNAMICBASE:NO`.
  - It also builds `il_target.exe` (the 1b `cl` line moves here).
  - Phase 3 replaces this with CMake targets (GAS patch site).

### 3. Scenario format
`scenario.toml` (`tomllib`, stdlib). Every key is optional:
```toml
target = "il_target"          # or "il_target_lua52"; selects _base/<target>.ini (+ generated lua db sections)
stage_dirs = ["LuaJIT"]       # stage/EEex/loader subdirs copied flat; ["Lua52"], ["Lua52", "v2.7.3.0"], …
runs = 1                      # 2 = cache checks; check.py's between_runs(tmp) runs in between
until = []                    # "log:<regex>" / "file:<relpath>": poll, then kill the loader when all hold
allow_log = []                # regexes for [!] lines expected here
result = true                 # false: no result.txt expected (DLL-side expected failures)
stdout = false                # capture loader stdout into stdout.txt (missing-exe only)
timeout = 120
skip = []                     # environments: "windows", "wine", "linux"
xfail = {}                    # env -> note; strict: an unexpected PASS fails the suite
```
- The scenario's `InfinityLoader.ini` holds `[General]` plus its own sections. The runner appends `_base/<target>.ini` and injects `LuaLibrary=` as 1b does. Text append, no INI rewrite.
- `il_check.lua` (~15 lines):
  - `check(name, fn)` → `PASS name` / `FAIL name: err`, flushed per line;
  - `expect(key, value)` → `EXPECT key value`;
  - `done()` → `DONE`;
  - `libname(base)` → `base.dll` or `lib<base>.so`, keyed on `package.config`.
- Optional `check.py` defines up to three hooks: `setup(tmp)`, `between_runs(tmp)`, `check(tmp, env) -> list[str] of failures`. Python-side file checks go here: the INI cache, dump files, zips.

### 4. `tests/run_e2e.py`
Usage: `run_e2e.py <stage_loader_dir> <bin_dir> [-k NAME]`. It replaces the 1b `<dir>...` form; pixi tasks and `test_wine.sh` follow.

Per scenario, in `build/e2e/<name>/`, wiped first:
1. Copy `<stage>` top-level files, each `stage_dirs` entry flat, all top-level files of `<bin>`, `_common/il_check.lua`, and the scenario dir. Append the base INI, generate the lua52 db sections (function `i` of `il_lua52_funcs.h` at offset `40 + 8*i`: 16-byte magic, then `&g_L`, `&malloc`, `&free`), then call `setup()`.
2. Run the loader (1b launch code: hidden new console on Windows, `$WINE` and `wineserver -k` on timeout).
   - With `until`, it polls every 0.2 s and kills the loader once every condition holds. On native Windows, the loader's job object takes the target with it; under Wine, `wineserver -k`.
3. Checks for each run:
   - `result.txt` ends with `DONE` and has no `FAIL` (if `result`);
   - every `EXPECT k v` equals `target.txt`'s `k`;
   - every `[!]` log line matches `allow_log`. Skipped when `until` has a `log:` condition: those scenarios exist to produce errors, and the loader logs follow-up `[!]` lines (e.g. `patchExe() - Initialization failed`);
   - before the scenarios, every `unit_*` executable in `<bin>` runs (under `$WINE` when set). Its `PASS`/`FAIL` lines go into the same table as a `unit/<name>` row. That's ~10 lines, so Wine and, later, Linux run the unit tests with no extra plumbing;
   - each `until` condition was met;
   - `check.py`'s `check()` returned no failures.
4. Report: PASS / FAIL / XFAIL / XPASS / SKIP per scenario, with check names, as a table on stdout and as markdown appended to `$GITHUB_STEP_SUMMARY` when set. It exits 1 on any FAIL or XPASS. Dirs of passing scenarios are deleted unless `IL_E2E_KEEP=1`; failing ones stay for the CI artifact.
- Environment: `wine` if `$WINE` is set, `windows` if `os.name == "nt"`, else `linux`.
- Size target ≤ ~200 lines, stdlib only.

### 5. Scenarios (✓ = 1b, migrated)
| Scenario | Target / stage_dirs | Asserts |
|---|---|---|
| `external` ✓ | il_target / LuaJIT, runs=2 | The 1b checks, rewritten with EXPECT; `between_runs` breaks the db pattern (cache path). |
| `internal` | lua52 / Lua52 | `Main.lua` sees `il_target_global == 42` and `before_patch.txt`; sets `il_from_main`; EXPECT `after_call_ret 12345`, `main_global`; all 59 Lua patterns resolved (proven by the script running at all). |
| `replace-internal` | lua52 / LuaJIT | `EarlyMain` runs before `before_patch.txt` exists and sets a global; `Main` runs after it exists and sees that global. EXPECT `after_call_ret`. |
| `pattern-list` | il_target, runs=2 | `IL_List[0] == 3` and EXPECT list1..3; run 2 is served from `CachedAddresses` (pattern broken in between). Possible xfail: the `.rdata` copy (see facts). |
| `pattern-ops` | il_target, `NoCache=1`, runs=2 | `ADD`; `READ BYTE/SHORT` (sign-extended); `DWORD/QWORD`; `PUSH, ADD` (RIP-relative decode via `disp`); `DISABLE_CODE_PROTECTION, WRITE DWORD n, ENABLE_CODE_PROTECTION` → EXPECT `write_slot n` on both runs; `WRITE BYTES` with `??`; no `CachedAddress` written (`check.py`). |
| `pattern-values` | il_target | `Value=4096`; `Type=LIST, Values=1,2,3`; `Unsupported=1` with a junk pattern → absent from the map, no `[!]`. |
| `exe-switch` | il_target | `ExeSwitch=1` with sections for both exe names (`il_target.exe`, `il_target`) and a decoy; a per-section `ExeSwitchAlias`. No global alias: it would rename the exe for every section. |
| `exe-switch-global` | il_target | Global `ExeSwitchAlias=il_target.exe:tgt,il_target:tgt` → `[!ExeSwitch-tgt-…]`; a per-section alias chained on the global one. |
| `extra-dbs` | il_target | `scripts/extra_pattern_dbs/x.db` resolves, and its `CachedAddress` is written into `x.db`. |
| `cache-mtime` | il_target, runs=2 | `between_runs`: poison `CachedAddress`, bump the exe mtime → run 2 rescans (correct address), and `CachedExeTime` is updated. |
| `api-memory` | il_target | Malloc/Free, Memset/Memcpy, Read/Write 8/16/32/64 (signed and U), Pointer, String/LString/StringAuto. |
| `api-bits` | il_target | BAnd/BOr/BNot/LShift/RShift/Extract, ToDecimalString(-5), PointerSize, Architecture. |
| `api-jit` | il_target | `JIT` of ABI-neutral code (`mov rax, addr; mov qword [rax], 42; xor eax, eax; ret`) → ExposeToLua → call → read 42; JITGetSize; JITAtInternal into AllocCodePageInternal (within ±2 GB of GetImageBase); CFunctionToPointer; Disable/EnableCodeProtection + SetSegmentProtection(".text", 0x40) write/read-back on the marker. EXPECT `image_base`. |
| `api-modules` | il_target | LoadLibrary(`libname("LuaProvider")`), GetProcAddressInternal (`InitLuaProvider` ≠ 0, a bogus name = 0), GetLuaLibraryProc("lua_gettop") ≠ nil. |
| `api-lua` | il_target | Add/Get/SetLuaRegistryIndex; RunWithStack; RunWithString; IterateRegex; SelectFromTables; DoFile; GetMicroseconds increasing; ProcessThreadQueue doesn't crash. |
| `api-patterns` | il_target | GetPatternMap write → read-back (the `onPatternMapChanged` path); the six `Hardcoded_*` exports (doLuaFile, getLuaState, …) are non-nil. |
| `scripts-override` | il_target | `scripts/override/EEex_Main.lua` wins over `scripts/EEex_Main.lua` (which writes FAIL); DoFile falls back to the base folder. |
| `zip-support` | il_target, `EEZipSupport=1` | `setup()` builds `mod.zip` (game dir) and `dlc/d.zip` with `scripts/…` entries, one in a subdir and one outside `scripts/`. `engine.lua` sets `engine_name="il_e2e_none"`. `Main.lua` comes only from the zip; `check.py` asserts the right files are in `override/` and the excluded ones aren't. |
| `cmdline-logfile` | il_target, `CommandLineArgs=alpha "beta gamma"` | EXPECT `arg1`/`arg2`; `il.log` exists and has loader lines. |
| `bindings` | lua52 / Lua52 + v2.7.3.0 | `EEex_OpenLuaBindings("LuaBindings-v2.7.3.0", cb)`: `cb` ran, a tolua class global (`CGameSprite`) exists, `CGameSprite::MakeLocal` is in the pattern map. `allow_log`: `Binding pattern \[.*\] missing`. A load smoke test only. |
| `fail-missing-exe` | `ExeNames=nope.exe`, `stdout=true`, `result=false`, `allow_log` for the ExeNames line | The `[General].ExeNames` line is in stdout or the log; the loader exits by itself; there's no `target.txt`. Runs under Wine too. |
| `fail-luapatchmode` | `LuaPatchMode=BOGUS`, skip wine | `until log:LuaPatchMode must be either`. |
| `fail-pattern` | junk db pattern, skip wine | `until log:Could not find \[IL_Missing\]\.Pattern`. |
| `fail-scriptfolder` | no ScriptFolder, skip wine | `until log:ScriptFolder must be defined`. |
| `crash` | il_target, `CommandLineArgs=crash`, `AggressiveCrashHandler=1`, `allow_log = ["Crash detected", "Crashing thread had Lua state"]` | `until file:InfinityLoader_Crash/InfinityLoader_Crash_0.log`; `check.py`: both `.dmp` files are non-empty. Runs under Wine; `skip=["wine"]` only if it fails there. |

Phase 3 additions (not now): `Symbol=`, the Linux crash expectation, Linux targets.

### 6. pixi + CI
- **win-64 tasks:**
  - `il-target` → `python tests/build_targets.py`; it also builds the unit tests. No `inputs`/`outputs`: the unit tests compile loader sources and link `InfinityLoaderCommon.lib`, which an input list would miss, and the build takes seconds.
  - `test` → `python tests/run_e2e.py build/stage/EEex/loader build/test`.
- **`tests/test_wine.sh`:**
  - Honour `IL_WINTEST_DIR`: skip `gh` and use that dir.
  - Pass `-R "$(git remote get-url origin)"` to `gh run list`/`download`.
  - Call the new runner CLI.
- **`.github/workflows/build.yml`:**
  - `windows` job: unchanged steps. Add `if: failure()` upload of `build/e2e/` as `e2e-failures`.
  - New **`wine`** job (`ubuntu-latest`, `needs: windows`):
    - `actions/download-artifact` of `InfinityLoader-windows-x64-test`;
    - `apt-get install` a pinned host-lib list for Kron4ek wow64 (start with `libfreetype6 libfontconfig1 libgnutls30t64`; trim or extend on the first run, then pin);
    - `setup-pixi`;
    - `IL_WINTEST_DIR=… pixi run test-wine`;
    - `e2e-failures` upload on failure.
  - The runner writes the summary table in both jobs.

### 7. Unit tests (`tests/unit/`)
Scope is the pure logic that Phases 2–3 rewrite or depend on. Everything else stays with the scenarios.
- **Build.** `build_targets.py` compiles each test with the DLL project's flags, taken from `InfinityLoaderDLL.vcxproj`:
  - `/std:c++20 /DUNICODE /D_UNICODE /DSHARED_MEMORY_DLL_HOST /DASMJIT_STATIC /DASMTK_STATIC`, with its include dirs;
  - links against `InfinityLoaderCommon.lib` from the Deploy build;
  - add other DLL `.cpp` files (e.g. `protection_util.cpp`) only as far as the linker demands, and a stub only where a symbol would drag in the whole DLL.
  - Output: `build/test/unit_*.exe`, so they ride along in the existing `-test` artifact.
- **Portability.** Strings go through `TEXT()`/`String`, which is `wstring` on Windows (Unicode build) and `std::string` on Linux, so the same test sources compile in Phase 3.

| Test | Cases |
|---|---|
| `ini_util_test` | `decodeByteString`: hex in both cases, `??` wildcards, odd length, bad char (error text). `findByteList`: hit at start/middle/end, a wildcard hit, a miss, a pattern longer than the section. `resolveAliasTarget`: empty, a hit, a miss, malformed (`a`, `a:b:c`). `handlePatternOperations` on a local buffer: ADD ±, READ BYTE/SHORT/DWORD/QWORD with sign extension, WRITE BYTE…QWORD/BYTES with `??`, PUSH + bare ADD, a stack underflow, a bad op/arg (returns `false`). |
| `ini_test` | `GetINIStr`/`GetINIStrDef`/`GetINIBoolDef`/`GetINIUIntPtrDef`/`GetINILongLong`/`SetINI*`/`INISectionExists` against the golden cases in `ini_cases.txt`: case-insensitive section/key, whitespace around `=`, quoted values, `;` comments, duplicate keys/sections (first wins), an empty value vs a missing key, a missing file, a long value, write-back that keeps the other lines. On Windows the wrappers *are* the Win32 profile API, so the golden table records its real behaviour. Phase 3's portable reader must pass the same table. That replaces the master plan's Phase 3 "INI round-trip" self-check with a stricter one. |
| `assembly_writer_test` | `AssemblyWriter` aimed at a local buffer emits the exact `writeCallHookProcAfterCall` sequence: CallToAddress, Push/PopVolatileRegisters, Align/Undo, CallToAddressFar, JmpToAddress (near and far), WriteArgImmediate32/64 for args 0–3. Expected bytes are checked into the test. They are the Win64 reference; Phase 3 adds a SysV expectation next to them. |

A failing unit test on untouched code is an `xfail` with a note, the same rule as the scenarios. It's recorded in `tests/unit/xfail.toml`, which maps `"<test>/<check>"` to `{ <env> = "note" }` and is read by the runner with the same strict XFAIL/XPASS rule. Expect Wine entries for `ini_test`: Wine has its own profile-API implementation and may differ from Windows on edge cases. The LIST over-read stays a scenario, because it depends on the real section layout.

### 8. Coverage (Windows CI, not a gate)
- In the `windows` job, after `pixi run test`, a step with `continue-on-error: true`:
  - installs OpenCppCoverage (pinned release installer, sha256-checked; add it to `ci-prereqs`);
  - runs `OpenCppCoverage --cover_children --sources <repo> --excluded_sources <repo>\tests --excluded_sources <repo>\lib_source --export_type cobertura:build/coverage.xml --export_type html:build/coverage -- python tests/run_e2e.py …`. That covers the unit tests and the scenarios: loader, injected DLL and providers. The PDB paths embedded by the Release build resolve on the runner itself.
  - the step sets `GITHUB_STEP_SUMMARY: ""`, so this debugger-affected run doesn't add a second results table;
  - a separate, short inline Python step (summary left on) puts the per-module line rate from the Cobertura XML into `$GITHUB_STEP_SUMMARY`;
  - uploads `build/coverage/` as the `coverage` artifact.
- **Why not a gate:** OpenCppCoverage runs the processes under a debugger. `IsDebuggerPresent()` changes the crash path (`exceptionFilter`), so `crash` and the `fail-*` scenarios can behave differently, or hit their timeout. The gating run stays the plain `pixi run test`.
- The numbers go into "As built" as the baseline. No threshold. Phase 3 does the same with gcov on Linux and compares per module.

### 9. Docs and bookkeeping
- `README.md`: one line on `tests/scenarios/` and `run_e2e.py -k`.
- `master-plan.md`:
  - 1c section: link `phase-1c.md` and note "it wins";
  - Critical files: `il_target_crash.c` and `gen_lua52_db.py` → as built;
  - tick 1c when done.
- `phase-1c.md`: an "As built" section recording the baseline table and every `xfail` with its note.

## Order of work (each step verified before the next)
1. `git mv tests/fixture tests/scenarios/external`; write the runner, `il_check.lua`, and the `_base/` split; convert `external`. In the same step, switch `il_target.c` to `key value` output plus `test_wine.sh` and the win-64 `test` task to the new runner CLI: the CI artifact's old target writes bare numbers, and both callers still pass three dirs. Push.
   - Check: the CI `windows` job passes `external`; then `pixi run test-wine` on the Deck against that run's artifact.
2. Extend `il_target.c` (new marker fields, lists, args, crash), add `build_targets.py`, and add the il_target-only scenarios. Push.
   - Check: the CI `windows` job is green or has an explained xfail.
3. lua52 target + asm + the `internal` / `replace-internal` / `bindings` scenarios. Push.
   - Expect fixups (Lua 5.2 layout, patch-site encoding). A failure caused by **loader** behaviour becomes an xfail plus a note; a failure caused by the **test** gets fixed.
4. Expected-failure and crash scenarios. Push.
5. Unit tests (`tests/unit/`, build + runner hook). Push.
   - Check: green on Windows CI, also under `test-wine`; the golden INI table matches Win32 behaviour.
6. The coverage step. Push.
   - Check: the `coverage` artifact opens; the summary lists InfinityLoader, InfinityLoaderDLL, InfinityLoaderCommon, InfinityLoaderUtil and both providers.
7. The `wine` CI job, plus `IL_WINTEST_DIR` and `-R` in `test_wine.sh` (its CLI change landed in step 1). Then decide on skips: `skip = ["wine"]` only where Wine provably can't observe the result.
8. **Prove the gate bites** (local throwaway edits, not committed):
   - break one Lua assertion → FAIL;
   - remove an `allow_log` → FAIL;
   - make an xfail pass → XPASS fails the run;
   - remove an `until` line match → timeout FAIL;
   - flip one expected byte in `assembly_writer_test` → unit FAIL.
9. Docs and master-plan updates, then `sceptical-validator` (CLAUDE.md), iterated to PASS. Commit per step with the `commit` skill.

## Verification
- `pixi run test` in the CI `windows` job: every scenario PASS or XFAIL; the step summary shows the table.
- CI `wine` job: the same, minus written `skip`s.
- Locally: `pixi run test-wine` (and `RUN_ID=…`, `-k <name>`) on the Deck.
- The `coverage` artifact and summary exist; their numbers are in "As built".
- `git diff master --stat -- '*/source/*' '*/headers/*' '*/header/*'` is empty: no source change.

## Risks
- **Lua 5.2.4 layout vs LuaProvider52's reimplementation.** If `internal` fails inside `lua_absindex`-style helpers, the stand-in's Lua build doesn't match the game's. Try `/DLUA_COMPAT_ALL` on and off before calling it a finding.
- **Hidden MessageBoxes** (crash handler, msvcp version check) hang until `until`/timeout. Both are handled by kill-on-condition.
- **Wine host libs:** the apt list is found by trial on the first run, then pinned.
- **LuaJIT numbers are doubles:** keep test values below 2^53 (addresses are).
- **Unit-test linking:** including `ini_util.cpp` pulls in `sharedState()`, `FPrint` and the protection helpers. If the dependency chain grows past a couple of files, test that function through a scenario instead of stubbing half the DLL.
- **Coverage under a debugger** may hang scenarios until their timeout. That's acceptable because the step doesn't gate; if it doubles the CI time, run coverage on `master` pushes only.
- **CI time:** ~25 scenarios × a few seconds natively. Wine is slower; the first `wineboot` stays outside the timeouts, as in 1b.

## Not covered (deliberately)
`LuaGlobalsPrefix`/`ExtenderName` overrides, `TargetSpawnsConsole`/`KeepConsoleAttached`/console behaviour (a Windows-only exclusion in Phase 3), `Print`/`PrintErr` output (log-only), `MessageBoxInternal`, `RtlAddFunctionTable`, EEex.dll itself (needs the game, Phase 4). Unit tests for code that only exists after the port (the `.symtab` resolver, the base-relative cache): Phase 3. A coverage threshold: decided once the baseline number exists.

## As built
Baseline: CI run 47230055756, `windows` and `wine` jobs both green, plus `pixi run test-wine` on the Deck.

| Row | Windows | Wine |
|---|---|---|
| `unit/assembly_writer` | PASS (16) | PASS |
| `unit/loader` | PASS (25) | PASS |
| `unit/ini` | PASS (26) | XFAIL: `get_long` |
| `unit/ini_util` | XFAIL: `op_write_bytes_bad_hex_fails`, `find_stays_in_section`, `list_stays_in_section` | XFAIL: same |
| `api-bits`, `api-exports`, `api-jit`, `api-lua`, `api-memory`, `api-modules`, `api-patterns` | PASS | PASS |
| `bindings`, `bindings-luajit`, `internal`, `replace-internal`, `winmain-hook` | PASS | PASS |
| `print-replacement` | PASS | PASS (its `il.log` check is Windows-only) |
| `cache-mtime`, `cmdline-logfile`, `crash`, `exe-switch`, `exe-switch-global`, `external`, `extra-dbs` | PASS | PASS |
| `pattern-list`, `pattern-ops`, `pattern-values`, `scripts-override`, `zip-support` | PASS | PASS |
| `fail-missing-exe` | PASS | PASS |
| `fail-luapatchmode`, `fail-pattern`, `fail-scriptfolder` | PASS | SKIP: the DLL's log lines never reach `il.log` under Wine |

**xfails** (`tests/unit/xfail.toml`):
- `ini_util/op_write_bytes_bad_hex_fails` (all envs): `WRITE BYTES` with bad hex logs the error but `handlePatternOperations` returns success (`return true` without `result = false`).
- `ini_util/find_stays_in_section` (all envs): `findByteList` bounds the start of a match, not its end, so a match may run past the section.
- `ini_util/list_stays_in_section` (all envs): the LIST rescan passes the full `sectionSize` from each later start (`ini_util.cpp:662`), so `findINICategoryPattern` returns a match past the section.
- `ini/get_long` (Wine): Wine truncates a profile value longer than the 1024-char buffer without setting `ERROR_MORE_DATA`. `GetINIStr` only retries when `ProtonCompatibility` is set (`infinity_loader_common.cpp:632`). Phase 3's reader must return the whole value.

**Known bug, not pinned:** `temporaryPrintReplacementLua` passes the arg index to `lua_typename()`, which wants a type tag, so a table arg is reported as `userdata`. `print-replacement` checks the prefix and the conversion error but not the type name: an xfail there would also hide a break in the prefix.

**Suspected bugs that did not show:**
- `pattern-list` gets 3 hits, not 4. The LIST rescan's over-read (`findByteList(curAddress, sectionSize, …)`) is real, but it can't reach the `.rdata` copy. `ini_util_test` pins both over-reads as xfails: `find_stays_in_section` and `list_stays_in_section`.

**Differences from the plan above:**
- The INI golden table is in `tests/unit/ini_test.cpp`, not a separate `ini_cases.txt`, and it skips duplicate sections and `;` lines (behaviour not pinned down). An empty value reads as unset, the same as a missing key.
- `ini_test` must call `CreateMappedMemory` first: `GetINIStr` reads the Proton flag from it.
- `unit.h` prints with `fputs`, because `infinity_loader_common_types.h` `#define`s `printf`/`fprintf` away.
- `api-modules` looks up `lua_gettop` in the Lua library: the providers export C++-mangled names only.
- `api-jit`: `JITAtInternal`'s check function returns `nil` to keep the address. Returning one re-relocates and loops.
- `fail-missing-exe` has no `allow_log`: its line goes to stdout before `LogFile` takes over.
- `assembly_writer_test` checks each primitive the hook uses (call/jmp near and far, push/pop, align/undo, arg immediates, flush), not the composed `writeCallHookProcAfterCall` sequence. The composed hook is proven end to end by `internal` and `replace-internal`.
- `bindings` opens `"LuaBindings"`: the stage holds `v2.7.3.0/LuaBindings.dll`.
- `api-jit`'s `code_protection` rewrites a byte with its own value, so it proves only that the protection calls work and the page stays readable. `pattern-ops` proves a real write through `DISABLE_CODE_PROTECTION`.
- `cmdline-logfile/check.py` looks for the literal `[InfinityLoader.exe]`; Phase 3 changes it for the Linux loader name.
- Step 1's `git mv tests/fixture` was committed together with the rewrite of its files (2b84467), so git sees only `InfinityLoader.db` as a rename.
- `winmain-hook` proves the log redirect by the target's own `target_log.txt` not being written. The shim's line doesn't reach `il.log` even natively: the DLL has detached from the console by then (open question, not an xfail).
- `api-exports` calls the `Hardcoded_*` entry points through a JIT stub; `newLuaState` on the main thread logs the expected "more than once" line.
- The CI `wine` job needs no display or extra host libs beyond `libfreetype6 libfontconfig1 libgnutls30t64`.

**Gate bites** (step 8, local throwaway edits under Wine):
- a broken Lua assertion gives FAIL;
- an xfail on a passing scenario gives XPASS and exit 1;
- an `until` that never holds gives a timeout FAIL;
- an `[!]` line outside `allow_log` fails `judge()` (checked directly, because DLL log lines don't reach `il.log` under Wine);
- a failing unit check gives FAIL (seen for real: `unit/ini` on Windows in run 47226609828, `get_long` under Wine before its xfail).

**Coverage** (OpenCppCoverage, line rate; not a gate), merged over the unit tests and every scenario. Baseline: CI run 47230055756. Follow-up: CI run 47312882257.

The report leaves out third-party code (`lib_source`, asmjit, asmtk), the generated `LuaBindings.dll` (222k lines; instrumenting it also made `bindings` time out) and `crash_handler.cpp` (Windows never calls the unhandled-exception filter while a debugger is attached). Unit tests build with `/Od` so their lines match the source. The summary's total counts each source file once, a line covered if any module copy ran it.

| Module | Baseline | Follow-up |
|---|---|---|
| InfinityLoader.exe (more lines: `unit_loader` builds it with `/Od`) | 65.1% (136/209) | 77.1% (239/310) |
| InfinityLoaderCommon.dll | 82.1% (664/809) | 82.7% (669/809) |
| InfinityLoaderDLL.dll (without asmjit/asmtk) | 74.9% (1074/1433) | 86.4% (1280/1482) |
| InfinityLoaderUtil.dll (without the crash handler) | 7.4% (5/68) | 100% (5/5) |
| LuaProvider.dll (both providers: same file name) | 64.8% (158/244) | 73.7% (331/449) |
| LuaBindingsCore.dll | 0% (timed out) | 63.0% (542/860) |
| **total, without LuaBindingsCore** (like for like) | 74.4% (2147/2886) | 83.2% (2510/3018) |
| **total** | n/a | 78.7% (3052/3878) |

`unit/loader` (25 checks) includes `infinity_loader.cpp` behind macro fakes, one per Win32 call it checks, and fails each in turn: process launch and injection, the msvcp140 version check, the log-file redirect. What is left is mostly error branches in the DLL and InfinityLoaderCommon, which `#include` too much (Lua, asmjit) for the same trick to stay small, and tolua operator events and `tolua_is` overload checks that need a binding class with operators. `crash` still fails under the debugger; it passes in the gating run.
