# Phase 1b: Windows regression baseline (detailed plan)

Parent: [master-plan.md](master-plan.md), section "Phase 1b". This file replaces that section's details. It records what reading the code changed.

## As built (deviations from the plan below)
- **No log-based cache check.** Under Wine the DLL's output never reaches `il.log`: there's no console to attach to, the same as under Proton. So after run 1, `run_e2e.py` asserts that the db got a `CachedAddress`, then breaks the db `Pattern`. Run 2 can only pass through the cache. This works on Windows and Wine alike. The `[!]` check stays; under Wine it covers only the loader's own lines.
- **`il_target.c` is MSVC-only.** A GNU `section(".text…")` attribute gives a second, data-flagged `.text` section that the scanner never sees. Phase 3 adds the Linux variant.
- **CI runner** `windows-2025-vs2026`, which has toolset v145, so there's no v143 fallback.
- **Tasks:**
  - `luajit` is split into `luajit-src` (copy) + `luajit` (`cwd`), to avoid backslash paths.
  - `setup-wine` skips via `test -x`, not pixi `outputs`.
  - `test-wine` is `tests/test_wine.sh`.
  - `WINEDLLOVERRIDES` also disables the Mono/Gecko prompts (`mscoree,mshtml=`).
- **The first CI run (47124219276) found three things the plan didn't foresee. 1a's win-64 build had never run.**
  - **`DEPLOY_DIRECTORY` is ignored as an env var.** `User_Macros.props` defines it as an empty property, which hides the env var. It's now passed as `-p:` (a global property), which also reaches Deploy's child builds.
  - **The committed `lib/x64/minizip.lib` + `zlibstatic.lib` don't link.** They hold `/GL` objects built by MSVC 14.51.36231, and the runner has 14.52, which refuses them (C1047). Runner MSVC versions drift (runner-images #14140), so pinning one doesn't last. `scripts/windows_ci_prereqs.py` (pixi `ci-prereqs`, CI only) rebuilds both libs from the same pinned zlib 1.3.1 tarball as the Linux build; the headers in `lib_headers/` are identical to it.
  - **No legacy DirectX SDK on the runner.** The same script installs the D3DX9 headers from Microsoft's `Microsoft.DXSDK.D3DX` NuGet (sha256-pinned) at the exact June 2010 path the vcxproj files include. Only headers are needed: nothing links `d3dx9.lib`.
- **Local dry run** (Deck, Wine 11.23): PASS, with the EEex-installed Windows loader (`/mnt/modbox/games/bgee/game/eeex/loader`, which ships `luajit/lua51.dll`) plus a scratch MinGW build of the target. A bad pattern fails. A changed exe mtime together with a broken pattern fails.

- **Gate passed** at 684b82c: CI run 47146515760 is green (`pixi run test` prints PASS natively), and `pixi run test-wine` passes against that run's artifact.

## Goal
One end-to-end smoke test that drives the real path: loader → suspended target → DLL injection → pattern scan → LuaProvider → Lua script.
- It must pass on **untouched source**. The 1b commit changes no file under any project's `source/`/`headers/` dir. If the test needs a source change to pass, stop: that is a finding for the user, not a fix.
- It runs natively in Windows CI on every push. That run is the regression gate for Phases 2–4.
- Locally on the Deck, `pixi run test-wine` runs the same test under a pinned Wine against the CI-built binaries.

## What the code dictates (facts found while planning)
These correct the master plan's 1b sketch.

| Fact | Source | Consequence |
|---|---|---|
| `LuaPatchMode=EXTERNAL` runs `<ScriptFolder>\<LuaGlobalsPrefix>Main.lua`. `EarlyMain.lua` runs only in `REPLACE_INTERNAL_WITH_EXTERNAL`. | `infinity_loader_dll.cpp:1898-1903` | The fixture script is `scripts/EEex_Main.lua`, not `EarlyMain.lua`. |
| `EXTERNAL` needs `[General].LuaLibrary`. The Lua52 provider would need a Lua 5.2 DLL, and there is none. | `shared_state.cpp:63-84,141-145` | Use **LuaJITProvider + `lua51.dll`** with `LuaVersionExternal=5.1-LuaJIT`. Deploy doesn't build `lua51.dll`, so 1b adds a test-only build of it (not shipped in the zip). |
| After `Main.lua`, `Hardcoded_free`/`Hardcoded_malloc` **must** resolve by pattern, otherwise there's a `[!]` error. They are looked up in **the INI** (`iniPath()`), not the db. Only the db's sections are scanned by `findPatterns`. | `infinity_loader_dll.cpp:1546,1905-1906`; installed `infinityloader.ini` | The fixture INI carries `Hardcoded_malloc`/`Hardcoded_free`. The db carries the test marker. |
| Pattern sections support `Operations=ADD n, READ QWORD`. | `ini_util.cpp:335-450` | The target puts a marker struct in `.text`: 16 magic bytes, then `&malloc` and `&free`. One magic string serves all three patterns. |
| The DLL calls `AttachConsole(loaderPid)` and shows a **MessageBox** if it fails (not under Wine). It fails if the target already has a console. | `infinity_loader_dll.cpp:1307-1330` | The target is a **GUI-subsystem** exe, like the game. `run_e2e.py` starts the loader with `CREATE_NEW_CONSOLE` + `SW_HIDE`, so a console always exists in CI. |
| On error the loader blocks on `std::cin.get()` and the DLL blocks on `_getch()`. The loader always exits 0. | `infinity_loader.cpp:612-617`, `infinity_loader_dll.cpp:2189-2191` | Run with `stdin=DEVNULL` and a hard timeout that kills the loader; its job object kills the target. Judge by files and the log, never by the exit code. |
| The pattern cache stores **absolute** addresses, keyed on the exe's mtime. | `infinity_loader_dll.cpp:263-301`, `ini_util.cpp:615-700` | Link the target `/DYNAMICBASE:NO` (stable base, like the game) and run the loader **twice** in the same dir: the second run exercises the cached path. Phase 3 reuses this to prove Linux's base-relative cache. |
| `ExeNames` and `InfinityLoader.ini`/`.db` are resolved from the **cwd**. `LoadLibrary("InfinityLoaderDLL.dll")` searches the target's dir. | `infinity_loader_common.cpp:723-771` | Everything goes flat into one temp dir, with cwd set to it. |
| Errors print with the `[!]` prefix. `Debug=1` prints `Using cached pattern addresses: true/false`. | throughout | Log assertions key on those strings. |

## Deliverables

### 1. `tests/il_target.c` (~20 lines)
```c
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#ifdef _WIN32
#pragma section(".text", read, execute)
#define IL_IN_TEXT __declspec(allocate(".text"))
#else
#define IL_IN_TEXT __attribute__((section(".text.il_marker"))) // Phase 3; merged into .text by the default linker script
#endif
// The loader only scans .text; the pointers let the fixture resolve Hardcoded_malloc/free via `ADD n, READ QWORD`.
IL_IN_TEXT const struct { char magic[16]; void* (*m)(size_t); void (*f)(void*); }
	il_marker = { "IL-E2E-MARKER-1", malloc, free };

int main(void) {
	FILE* out = fopen("target.txt", "w");
	if (!out) return 1;
	fprintf(out, "%llu\n", (unsigned long long)(uintptr_t)&il_marker);
	return fclose(out) != 0;
}
```
- Windows build: `cl /nologo /O2 /MT tests\il_target.c /Fo:build\test\ /Fe:build\test\il_target.exe /link /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup /DYNAMICBASE:NO`.
  - `/MT`: `&malloc` must be a link-time constant (a dllimport isn't), like the game's static CRT.
  - `/SUBSYSTEM:WINDOWS`: no inherited console, so `AttachConsole` works.
- `target.txt` is written by the target **after** the DLL's `Init` returned, which proves the process resumed normally.

### 2. `tests/fixture/`
- `InfinityLoader.ini`
  ```ini
  [General]
  Debug=1
  ExeNames=il_target.exe,il_target
  LogFile=il.log
  LuaLibrary=lua51.dll
  LuaPatchMode=EXTERNAL
  LuaVersionExternal=5.1-LuaJIT
  ScriptFolder=scripts

  [Hardcoded_malloc]
  Pattern=<hex of "IL-E2E-MARKER-1\0">
  Operations=ADD 16, READ QWORD

  [Hardcoded_free]
  Pattern=<same>
  Operations=ADD 24, READ QWORD
  ```
  - `lua51.dll` becomes `libluajit-5.1.so.2` in Phase 3. The script writes the fixture INI with the right name per OS, so there is one fixture file, not two.
- `InfinityLoader.db`: `[IL_E2E_Marker]` with `Pattern=<same hex>`. Phase 3 adds a `Symbol=` section; it's not added now because nothing parses it yet.
- `scripts/EEex_Main.lua`
  ```lua
  local addr = EEex_GetPatternMap()["IL_E2E_Marker"]
  local f = assert(io.open("result.txt", "w"))
  f:write(addr and string.format("OK\n%.0f\n", addr) or "MISSING\n")
  f:close()
  ```

### 3. `tests/run_e2e.py` (~70 lines, stdlib only)
Usage: `python tests/run_e2e.py <dir>...`. The top-level files of every `<dir>` (stage loader dir, its `LuaJIT/` subdir, and the dir holding `il_target` + the Lua lib) are copied flat into a fresh `tempfile.mkdtemp()`, followed by `tests/fixture/`.
- Launch: `[$WINE] InfinityLoader(.exe)`, with `cwd=tmp`, `stdin=DEVNULL`, and `timeout=120`.
  - On native Windows it also passes `creationflags=CREATE_NEW_CONSOLE` and a `STARTUPINFO` with `SW_HIDE`.
  - On timeout it kills the loader. Under Wine it also runs `wineserver -k`, taken from next to `$WINE`.
- Each run asserts:
  1. `result.txt` is `OK` + an address, `target.txt` exists, and the two addresses are equal.
  2. `il.log` has no line containing `[!]`.
- It runs twice in the same dir. Run 1 must log `Using cached pattern addresses: false`, run 2 `…: true`. `result.txt`/`target.txt` are deleted between the runs.
- On failure it prints the log and both files, then exits 1. On success it deletes the temp dir; `IL_E2E_KEEP=1` keeps it.
- **Self-check:** `python tests/run_e2e.py` with no dirs exits non-zero with usage. A broken fixture is caught by run 1 itself, so no extra test is needed.

### 4. `pixi.toml`
- **win-64** (needs a VS developer shell, like `build`):
  - `luajit`: copies `LuaJIT/` to `build/LuaJIT` (msvcbuild builds in-tree), runs `cmd /c "cd build\LuaJIT\src && msvcbuild.bat"`, and copies `lua51.dll` into `build/test/`. It sets `inputs = ["LuaJIT/src/**"]` and `outputs = ["build/test/lua51.dll"]`, so pixi skips it when nothing changed.
  - `il-target`: the `cl` line above (plus `mkdir -p build/test`).
  - `test`: `python tests/run_e2e.py build/stage/EEex/loader build/stage/EEex/loader/LuaJIT build/test`, with `depends-on = ["build", "luajit", "il-target"]`.
- **linux-64**, in the default env: no separate `wintest` env, because the default env already has `python` + `gh`. That's one less environment and no lock churn.
  - `setup-wine`: `curl -L` a pinned Kron4ek `wine-<ver>-amd64-wow64.tar.xz`, `sha256sum -c` against the pinned hash, and `tar -xJ --strip-components=1 -C build/wine`. `WINE_URL`/`WINE_SHA256` are set in the task's `env`, with `outputs = ["build/wine/bin/wine"]` so it runs once. The wow64 build needs no 32-bit host libs.
  - `test-wine` (`depends-on = ["setup-wine"]`), run through `bash -c`:
    - `RUN_ID=${RUN_ID:-$(gh run list -w build.yml -b "$(git branch --show-current)" -s success -L1 --json databaseId -q '.[0].databaseId')}`, then `gh run download "$RUN_ID" -n InfinityLoader-windows-x64-test -D build/wintest` into a fresh dir.
    - `"$WINE" wineboot -i`, outside the test's timeout.
    - Then `run_e2e.py build/wintest/stage/EEex/loader build/wintest/stage/EEex/loader/LuaJIT build/wintest/test`.
    - Environment: `WINE=${WINE:-$PWD/build/wine/bin/wine}`, `WINEPREFIX=$PWD/build/wineprefix`, `WINEDEBUG=-all`, `WINEDLLOVERRIDES="msvcp140,vcruntime140,vcruntime140_1=n,b;winemenubuilder.exe=d"`.
- *shortcut: Windows binaries aren't built locally on Linux; `test-wine` tests the CI artifact. Upgrade with clang-cl + xwin if offline Windows builds are ever needed.*

### 5. `.github/workflows/build.yml` (Windows job only; Phase 5 adds `linux` + `release`)
- `on: [push, pull_request, workflow_dispatch]`. All branches, so `test-wine` finds a run for `linux-port`.
- Job `windows` on `windows-latest`. Steps:
  1. `actions/checkout`
  2. `ilammy/msvc-dev-cmd` (x64)
  3. `prefix-dev/setup-pixi` (`cache: true`)
  4. `pixi run package`
  5. `pixi run test`
  6. Copy the app-local CRT for Wine: `$env:VCToolsRedistDir\x64\Microsoft.VC*.CRT\*.dll` → `build/test/`. The runner's redist is legal to redistribute app-local. Native runs don't need it.
  7. `upload-artifact` `InfinityLoader-windows-x64` (`dist/*.zip`) and `InfinityLoader-windows-x64-test` (`build/stage/EEex/loader/**`, `build/test/*.{exe,dll}`). The common root is `build/`, so the artifact holds `stage/…` and `test/…`.
- Toolset: if the image lacks v145, set `PlatformToolset=v143` through an env var that the win-64 `build` task forwards. No vcxproj is edited. The first run decides.

### 6. Docs and plan bookkeeping
- README "Building": add `pixi run test` for Windows, and `pixi run test-wine` (Linux, needs `gh auth login`).
- `master-plan.md`:
  - 1b section: link here, fix "EarlyMain" → `EEex_Main.lua`, drop the `wintest` env, and move "test also runs on Linux" to Phase 3 (the Phase 3 self-check already says so).
  - Phase 5: remove what 1b already delivered (the windows job, the test artifact).
  - Tick 1b when it's done.

## Order of work and verification per step
1. `il_target.c` + fixture + `run_e2e.py`. Check locally: `python tests/run_e2e.py` (usage error).
2. `pixi.toml` win-64 tasks + the workflow. Push to `linux-port` and get CI green.
   - This is also the **first real run of 1a's win-64 tasks** (`stage`/`build`/`package` were never executed on Windows), so expect fixups there.
   - A pass here is the baseline: the source is identical to `master` apart from 1a's build files.
3. `setup-wine` / `test-wine`. Check on the Deck: `pixi run test-wine` passes against step 2's artifact.
4. Prove the gate bites with a throwaway local edit, not committed. Corrupt the marker pattern in the fixture → `test-wine` fails, with the `[!] Could not find [IL_E2E_Marker].Pattern` log shown.
5. README + master-plan edits. Then the `sceptical-validator` gate (CLAUDE.md), iterated until PASS. Then commit.

## Not in 1b (deliberately)
- Linux e2e, the `Symbol=` entry, the CMake target for `il_target`: Phase 3, when the Linux loader exists. The fixture and script are already OS-neutral.
- The Linux CI job, tag releases, publish: Phase 5.
- Covering `INTERNAL` mode, hooks (`Hardcoded_InternalPatchLocation`), LuaBindings, EEex DLLs: not needed for a loader-path baseline. Phase 3 adds the AssemblyWriter hook check.

## Risks to watch
- **Headless MessageBox:** any code path that shows one hangs CI until the 120 s timeout. The timeout turns that into a failure, with the log printed.
- **`windows-latest` toolset:** if v145 is missing, use the v143 fallback above. v143 must still satisfy the loader's `msvcp140 ≥ 14.42.34433` check, which it does on current runner images.
- **Wine:** the first `wineboot` takes 20–60 s, outside the timeout. Without `$DISPLAY` there's no window, which is fine because the target creates none. If Wine's builtin CRT misbehaves, the app-local CRT plus the `n,b` override covers it.
- **`gh`:** `test-wine` needs `gh auth login` and Actions enabled on `mtmal/InfinityLoader`.
