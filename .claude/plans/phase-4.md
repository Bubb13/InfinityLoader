# Phase 4: EEex and LuaBindings on the Linux ELF (detailed plan)

Parent: [master-plan.md](master-plan.md), section "Phase 4". Where this file disagrees with the master plan's Phase 4 sketch, this file wins. Every such place is listed under "Deviations".

## Context
Phase 3 runs the loader, the core DLL, both Lua providers and LuaBindingsCore natively on Linux. The game-facing modules, `LuaBindings-v2.7.3.0` and `EEex-v2.7.3.0`, are still in `IL_UNPORTED`.

These two modules are generated from an IDA export of the MSVC `Baldur.exe`. Phase 3's spike hit its stop rule with 2873 GCC errors (phase-3.md "As built", spike item 4).

Phase 4 does four things:
- generates Itanium/SysV bindings from the same IDA header;
- writes the hand-written EEex `#else` branches;
- generates a Linux pattern db that resolves through `Symbol=`;
- proves that the stack loads in the real game.

Three decisions were taken with the user while planning:
- **Linux gets its own config files:** `InfinityLoaderLinux.ini` and `InfinityLoaderLinux.db`. On the case-insensitive game partition the Windows files would otherwise feed the ELF with Windows `Pattern=`/`Operations=`, Windows hook sites and a ScriptFolder full of Win64 asm.
- **The debug window is ported in-game:** ImGui SDL2 + OpenGL3 backends drawing inside the game's GL context.
- **The game gate proves "the stack loads",** not "EEex runs". EEex's own Lua has about 250 Win64 asm hook sites against Windows byte patterns, in the Bubb13/EEex repo. Porting them is a separate effort outside this repo.

## Ground rules
- Unchanged from earlier phases:
  - Linux code goes into `#ifdef _WIN32 / #else` branches in the existing files.
  - Nothing moves, and the vcxproj files don't change.
  - Shared lines change only in ways MSVC preprocesses to the same tokens.
- **The Windows generated output stays byte-identical.** Every generator change is behind `-abi=itanium`. The gate regenerates the Windows outputs and diffs them against the committed files.
- New Linux-only files (generator inputs, `.S`, the ImGui backends) are not added to any vcxproj.
- Each `shortcut:` gets a code comment in the standard form.

## What the code and binaries dictate (found while planning)
| Fact | Source | Consequence |
|---|---|---|
| All three Linux games (`baldursgate`, `baldursgateii`, `icewinddale`) have **identical `.symtab` names and addresses**, 31,133 symbols each. Only build-id, `luaopen_BaldurLUA` order and one string table differ. All report v2.7.3.0. | `nm` diff; `CChitin::GetVersionString` data | One Linux db serves all three. No `ExeSwitch` is needed on Linux. |
| Of the 575 symbol-like Windows db names, **512 match** (89 %): 478 by name or base name, plus all 34 `::VFTable` → `_ZTV…`. 41 are ambiguous (overloads, C1/D0/D1). The 63 unmatched are inlined (12, e.g. `CGameSprite::GetActiveStats`), file-static (≈35: `menus`, `yy_*`, `wordwrap`, `tolua_bnd_*`, …), Windows-only (`d3d`, `DrawReadPixels_DX`, `OpenIniFile`, `SDL_GetDisplayForWindow`) or libc (`rand`, `bsearch`, `strtoul`, `fwrite`). | `.symtab` vs installed `infinityloader.db` | `generate_linux_db.py` emits mangled names for the ambiguous entries (refused since `bd42b4d`) and a normalised-signature match for overloads. It lists the rest for hand work. |
| `.symtab` has **no local symbols**. | `nm` | Statics need Linux byte patterns or stay missing. |
| **Struct layouts differ** from the MSVC header. `CPersistantEffectListRegenerated : CObList` + `int` is 0x38 on Itanium (tail padding reused) and 0x40 on MSVC. So `CDerivedStats` is 0xca0 vs 0xca8, and `CGameSprite` is 0x5370 vs 0x5388. `CGameArea` (0x1120), `CInfinity` and `CGameObject` match. | disassembly; MSVC layout of the IDA header | GCC reproduces this by itself when the base is non-POD. The generated classes have `virtual_*` stubs, so they are polymorphic. A committed `static_assert` table locks it down (step 6). |
| **Vtables:** each Linux class has one extra slot. Slots 0/1 are D1/D0 (two destructors), where MSVC has one scalar deleting destructor. The rest of the order matches (checked on `CGameObject`'s first 6 slots). For example `CGameSprite` has 54 slots vs 53. | `_ZTV` relocs | `fixup_linux.py` replaces `Destruct(uint)` with two slots. The slot list is checked against `_ZTV` relocs (step 6). |
| MSVC `long` is 4 bytes, GCC's is 8. The bound engine function `long CDerivedStats::GetAtOffset(short)` says `long`, but the Linux engine returns 32 bits: `GetAtOffset` ends in `mov eax, [rdi+…]`, which zeroes the top half. Read as `long`, a stat of -5 becomes 4294967291. | `manual_types.txt:1396,1684`; objdump `0x15be33` | `fixup_linux.py` and `manual_types_linux.txt` retype scalar `long` returns and parameters of engine-pointer functions (`p_X`) to `int`. `$external_implementation` (EEex's own `long MatchObject`, `bindings.txt:166`) and `$constructor_fake` bodies keep `long`. The `CTypedPtrList<CPtrList,long>` type name stays. |
| The IDA header has `long double` 124 times. That is 8 bytes on MSVC and 16 bytes (16-aligned) on GCC. It reaches `CGameSprite` and `lua_TValue`. | IDA header | `fixup_linux.py` retypes it to `double`. |
| `offsetoftype` expands to `offsetof(T, m)`, and GCC's macro breaks on template commas. This accounts for 817 of the 2873 errors. | `generate_bindings.py:4648` | Emit `__builtin_offsetof` under `-abi=itanium`. |
| Engine calls go through free-function pointers with an explicit `this`. There are no member-function-pointer casts. `__thiscall` appears 198× in the generated code. | `generate_bindings.py:3038` | `__thiscall=` and `__forceinline` become CMake definitions. No generator change is needed. |
| MSVC returns user-defined types from member functions through a hidden pointer after `this`, and `manual_types.txt` encodes it by hand (`ScreenToViewport(CPoint* pResult, …)`, `GetCurrentCenterPoint(CPoint*)`, `GetVersionString_Internal(CString*)`, …). SysV returns trivially copyable types of 16 bytes or less in `rax:rdx`. Anything else gets its sret pointer **before** `this`. | `manual_types.txt:1087,1188,1298,1352,1383` | `manual_types_linux.txt` redeclares these with the SysV signature. An inline wrapper keeps the MSVC-shaped C++ API, so callers don't change. |
| The game calls `bootstrapLua()` once, at `main+0x39` (`0x129849`), at the same address in all three games. It creates `g_lua` and opens the libs. | objdump | `Hardcoded_InternalPatchLocation` is a generated wildcard pattern on that `call`. `Hardcoded_InternalLuaState` is `Symbol=g_lua`. |
| The game's SDL is static, **2.0.4** (`SDL_GetVersion`). `SDL_GL_SwapWindow` has one call site (`0x56f320`). The game installs no `SDL_SetEventFilter`. | objdump | The debug window hooks that one `call` and filters input with `SDL_SetEventFilter`. The SDL2 headers are pinned to 2.0.4. |
| `debug_window.cpp` is Win32 + D3D9 on its own thread. EEex only uses it for the uncap-FPS timing graphs (`uncap_fps.cpp:1317-1370`). | source | On Linux it draws on the main thread at swap time, so the graphs need no locks. |
| `profiler.cpp:386` hard-codes a Windows address and reads `rcx` as `this`. `profiler.db`/`function_names.db` hold Windows addresses. | source | GAS `.S` with the SysV volatile set. `this` comes from `rdi`, and the hard-coded address goes under `#ifdef _WIN32`. |
| Hand-written Windows-isms are few: `_mbsicmp`, `strcpy_s`/`strncpy_s`, `_stricmp`, `__forceinline`, `alloca`, `_time64`, NT TIB stack base, `QueryPerformanceCounter`, `EnumDisplaySettings`, DX9 vsync, `Override_crashHandler(EXCEPTION_POINTERS*)`, and the `.def`-only exports. | Explore inventory | Step 4 table. |
| `Common` already exports `FindExeSymbol` and `AllocateNear` on Linux. | `infinity_loader_common_api.h:113,117` | Hand-written Linux branches resolve SDL/libc functions with `FindExeSymbol` directly, with no db entries. |
| The generated `.cpp` files live in `source/<proj>/Generated/`, which CMake's recursive glob picks up. | `CMakeLists.txt:141,151` | CMake filters out `/Generated/` and adds `Generated_linux/`. |

## Deviations from the master plan's Phase 4 sketch
- **Linux config files:** `InfinityLoaderLinux.ini` and `InfinityLoaderLinux.db`, not shared files with `Symbol=` added. (The master plan's Verification 6 and phase-3.md assumed one shared db.) With separate files, Phase 3's Linux-only cache keys (`CachedOffset(s)`, `CachedLinuxExeTime`) no longer prevent anything, so step 8 deletes them. Linux keeps image-relative values under the Windows key names.
- **`__thiscall`:** a CMake definition, not a generator change.
- **One wrapper script, `scripts/generate_bindings/generate_linux.sh`,** for both v2.7.3.0 projects, instead of a `.sh` next to each `.bat`.
- **`packing_linux.txt`** is added only if the generator rejects RTTI names that are missing; the default is to reuse `packing.txt`.
- **`engine_lua_wrappers.txt`** needs no Linux variant: its bodies call the MSVC-shaped wrapper, which `manual_types_linux.txt` keeps.
- **Layout check:**
  - a committed `static_assert` TU, built in CI;
  - plus a local `scripts/elf_layout_facts.py` that derives `sizeof` (from `operator new` → ctor pairs) and vtable slots from the ELF.
  - This replaces `tests/layout_check.py`, which was local-only with a hand-written per-accessor disassembly.
- **Debug window:** the frame hook is a rewrite of the one `call SDL_GL_SwapWindow`, and input goes through `SDL_SetEventFilter`. SDL is reached via `FindExeSymbol`, not db patterns.
- **`time_util` refresh rate:** resolved with `FindExeSymbol("SDL_GetCurrentDisplayMode")`, not a new db pattern.
- **The game gate** uses a test ScriptFolder in this repo (`tests/game/`), not EEex's Lua.

## Deliverables

### 1. Plan bookkeeping
- Copy this file to `.claude/plans/phase-4.md`.
- In `master-plan.md`: link it under the Phase 4 heading ("phase-4.md wins").
- Update the memory `project-case-insensitive-games`: Linux now uses its own file names.

### 2. Spike (scratchpad, not committed, about half a day)
1. Run the generator on Linux with today's `.bat` arguments (both projects), writing into the scratchpad.
   - The output must equal the committed Windows files byte for byte. This is the baseline for "Windows output unchanged".
   - Run it twice with different `PYTHONHASHSEED` to check whether it is deterministic. If it isn't, the script pins `PYTHONHASHSEED=0`.
2. Run `g++ -fsyntax-only` on `LuaBindings` `EEexLua_generated.cpp` with:
   - `__thiscall= __forceinline=inline GLEW_NO_GLU`;
   - an empty `d3dx9.h`/`mbstring.h`;
   - `offsetoftype`→`__builtin_offsetof` hand-patched into the copy.

   Record the remaining error kinds. These drive `fixup_linux.py` and the Win32 type prelude.
3. Compile ImGui v1.92.8 `imgui_impl_sdl2.cpp` + `imgui_impl_opengl3.cpp` against the **SDL 2.0.4** headers, and record which SDL functions it calls.
4. Prototype `elf_layout_facts.py` on `baldursgate`: sizeofs from `mov edi, imm` + `call operator new` + `call X::X`, and `_ZTV` slots from the relocs.

If 1 fails (the generator isn't reproducible on Linux), stop and ask.

### 3. Generator (`scripts/generate_bindings/`, `Core-Shared-Files/generate_bindings/in/`)
- **`generate_bindings.py`**, gated by a new `-abi=itanium` flag (default `msvc`, which produces byte-identical output):
  - `offsetoftype` emits `__builtin_offsetof(__VA_ARGS__, member)`.
  - Nothing else unless the spike forces it. Every addition is listed in as-built.
- **New `fixup_linux.py`** calls `fixup.fixup(state)` first, then:
  - retypes `long double` → `double` everywhere, including the lua header pass;
  - retypes scalar `long` returns and parameters → `int` (MSVC `long` is 32-bit), **only on functions called through engine pointers** (`p_X`). It skips `$external_implementation` (`MatchObject` is EEex's own 64-bit `long`) and `$constructor_fake` bodies. Template arguments such as `CTypedPtrList<CPtrList,long>` keep their name;
  - replaces each `Destruct(unsigned int)` vtable slot with `Destruct()` (D1) followed by `DeletingDestruct()` (D0). This undoes `fixup.py`'s `addFunctionFieldParameter("Destruct", "unsigned int")`;
  - removes the D3D-only groups and fields that the Linux ELF lacks (`d3d`, `DrawReadPixels_DX`, …), as the spike lists them.
- **New `prelude_luabindings_linux.txt` / `prelude_eeex_linux.txt` / `in_lua/prelude_linux.txt`:**
  - copies of the Windows preludes without `<d3dx9.h>`/`<mbstring.h>` and the `_WIN64` `#error`;
  - plus `#include "win32_types_linux.h"`.
- **New `Core-Shared-Files/generate_bindings/in/win32_types_linux.h`:**
  - the by-value Win32 types from the spike list (`tagRECT`, `tagPOINT`, `tagSIZE`, `tagRGBQUAD`, `tagBITMAPINFOHEADER`, `_GUID`, `BOOL`, `INT`, `HRESULT`, `LRESULT`);
  - and opaque handles (`HWND__`, `HDC__`, `HGLRC__`).
  - Only what the generated code needs; the Linux engine has these fields with the same sizes.
- **New `manual_types_linux.txt`,** appended to `-inFiles` on Linux:
  - **SysV returns** for each hidden-pointer function. The list is found by grepping the bound functions for a first `result`/`pResult` parameter returning the same pointer type:
    - trivially copyable ≤ 16 bytes (`CPoint`, `CSize`, `CRect`): `p_X` returns by value;
    - otherwise (`CString`, anything with `Destruct`): `p_X(T* result, this, …)`;
    - in both cases the inline wrapper keeps today's `T* X(T* result, …)` signature.
  - **The 12 inlined functions**, as inline bodies taken from the Linux disassembly of an inlining caller (e.g. `GetActiveStats` → `m_bAllowEffectListCall ? &m_derivedStats : &m_tempStats`).
  - `SDL_GetWindowDisplayMode` for `uncap_fps.cpp:886`.
- **New `generate_linux.sh`** runs both projects' two passes with:
  - `-abi=itanium`, `-fixupFile=fixup_linux.py`, the Linux preludes and `manual_types_linux.txt`;
  - `PYTHONHASHSEED=0`.

  It writes:
  - `headers/<proj>_generated_linux/{Baldur_generated.h, Baldur_lua_generated.h}`;
  - `source/<proj>/Generated_linux/{EEexLua_generated.cpp, *_internal_pointers.cpp, *_baseclass_offsets.cpp}`. They are gitignored: `pixi run gen-bindings` (run by `configure`) makes them.

  The outputs are committed, like Windows.
- **pixi** `gen-bindings` = `bash scripts/generate_bindings/generate_linux.sh`.

### 4. Hand-written Linux branches
| File | Linux branch |
|---|---|
| `platform_linux.h` | `_stricmp`/`_mbsicmp` → `strcasecmp`; `strcpy_s`/`strncpy_s` (truncating, NUL-terminated); `#include <alloca.h>`; `_time64`/`_localtime64` → `time`/`localtime_r`. `__thiscall=`, `__forceinline=inline __attribute__((always_inline))` and `GLEW_NO_GLU` go in CMake. |
| `LuaBindings-Core-Shared-Files/source/main.cpp`, `EEex-Core-Shared-Files/source/main.cpp` | `InitBindings`/`OpenBindings` get `extern "C" BINDINGS_EXPORT`. `BINDINGS_EXPORT` is empty on Windows (the `.def` keeps working) and `EXPORT` on Linux. `getMemberPtr` gets a comment: Itanium member pointers are `{ptr, adj}`, and it is valid for non-virtual members only, which all 33 are. `Override_crashHandler` and the `OpenIniFile`-based `Override_chWriteInifile` export become `#ifdef _WIN32`. |
| `EEex.cpp` | Guard `<mbstring.h>`. `Override_crashHandler(EXCEPTION_POINTERS*)` → `#ifdef _WIN32` (the Linux crash path is the DLL's `sigaction`). The `0x%X` formats for pointers stay (cosmetic). |
| `time_util.cpp/.hpp` | `clock_gettime(CLOCK_MONOTONIC)` in µs. The highest refresh rate comes from `SDL_GetNumDisplayModes`/`SDL_GetDisplayMode`, resolved with `FindExeSymbol`. |
| `util.cpp` | `getStackBase` → `pthread_getattr_np` + `pthread_attr_getstack`, returning addr + size. |
| `uncap_fps.cpp` | `#ifdef _WIN32` the DX9 vsync branch (`:932-936`) and `DrawReadPixels_DX` (`:1281`). `:886` uses `SDL_GetWindowDisplayMode`. `_time64` comes from the shim. |
| `profiler.cpp` + new `profiler_assembly.S` | GAS `Profiler_Return`, saving rax, rcx, rdx, rsi, rdi, r8–r11 and xmm0–7. `SavedRegisters` gets `rsi`/`rdi` under `#ifndef _WIN32`. `:386` → `#ifdef _WIN32` (a Windows address). The paths use `PATH_SEP`. |
| `debug_window.cpp` | The Windows body goes in `#ifdef _WIN32`. The `#else` part (about 80 lines): see step 5. |
| `profiler`/`engine_function_names.cpp` | `"\\profiler\\…"` → `PATH_SEP`. |

### 5. Debug window in the game window (Linux)
- Vendor `imgui_impl_sdl2.{h,cpp}` and `imgui_impl_opengl3{.h,.cpp,_loader.h}` from ImGui **v1.92.8** (the vendored core's version) into `lib_source/ImGui` and `lib_headers/imgui`.
- **SDL headers:** `FetchContent` the SDL **2.0.4** source tarball (pinned sha256). Use the headers only, because the game's SDL is 2.0.4 and the backend picks its API by `SDL_VERSION_ATLEAST`.
- **`lib_source/ImGui/sdl_via_symbols.h`,** force-included (`-include`) into `imgui_impl_sdl2.cpp` only:
  - after `<SDL.h>`, it defines `#define SDL_X (*il_sdl::X)` for each function the spike found;
  - `il_sdl_resolve()` fills the pointers with `FindExeSymbol`, failing loudly on any miss.
- **GL:** the opengl3 backend's own loader dlopens `libGL.so.1`, which the game has already loaded. Nothing is added.
- **`debug_window.cpp #else`:**
  - `CreateDebugWindow()`, on first call: `il_sdl_resolve()`, then patch the one `call SDL_GL_SwapWindow` (pattern `Hook-SDL_GL_SwapWindow()-Call`, step 7). Its `rel32` is redirected to an `AllocateNear` stub `FF 25 00000000 <abs64>` → `swapHook(SDL_Window*)`, done with `VirtualProtect` around the 4-byte write. It needs no GL, so it works from `EEex_Main.lua`, which runs before the game creates its window.
  - `swapHook`:
    - on its first call (the GL context is current there): ImGui context + `ImGui_ImplSDL2_InitForOpenGL(w, SDL_GL_GetCurrentContext())` + `ImGui_ImplOpenGL3_Init()` + `SDL_SetEventFilter(filter)`;
    - every call: new frame → `drawGraphWindow()` (shared, unchanged) → render → `p_SDL_GL_SwapWindow(w)`.
  - `filter`: `ImGui_ImplSDL2_ProcessEvent`. It returns 0 for mouse events when `WantCaptureMouse` and for key events when `WantCaptureKeyboard`.
  - `IsDebugWindowOpen()`: a bool, set at create time and cleared by an ImGui close button.
  - The call comes from Lua (`EEex.OpenDebugWindow()`, the tolua binding in `EEexLua_generated.cpp:1130`) or from `EEex::OpenDebugWindow`.
- The CMake filter keeps excluding the `dx9`/`win32` backends.

### 6. Layout lock
- **New `scripts/elf_layout_facts.py <elf> <generated-header-dir>`** (local, needs the game):
  1. **sizeof:** for every `call X::X(...)` (C1/C2) directly preceded by `mov edi, imm32; call operator new(unsigned long)`, record `X → imm`.
  2. **vtables:** for each generated class with a `vtbl`, resolve `_ZTV<X>` + 0x10 slot relocs to demangled names, compare them in order with the generated `virtual_*` slots (names normalised), and print the mismatches.
  3. **output:** write `tests/unit/layout_v2.7.3.0.cpp` with one `static_assert(sizeof(X) == N)` per class found. It also includes the hand-verified field offsets from planning: `CGameSprite::m_derivedStats` 0x1120, `m_tempStats` 0x1dc0, `m_terrainTable` 0x3bf1, `m_targetId` 0x4c08, `m_bAllowEffectListCall` 0x4e8c, `m_nVisualRange` 0x52d8, `CGameArea::m_cInfinity` 0x5c8, `CInfinity::nNewX` 0x60, `m_fZoom` 0x484, `CGameObject::m_objectType` 8, `CDerivedStats::m_cSequencerList` 0x970.

  The script exits non-zero on any vtable mismatch.
- **CMake:** a compile-only `layout_v2.7.3.0` object library over that TU, with the LuaBindings include dirs, in `all`. CI then fails on any layout regression without the game binary.

### 7. Linux db (`scripts/generate_linux_db.py <windows-db> <elf>...`)
- For every Windows db section with a symbol-like name (not `Hook-*`, `Data-*` or `!ExeSwitch-*`), emit `[name]` + `Symbol=…`. The match order is:
  1. exact demangled name;
  2. `Construct`/`Destruct` → the `X::X`/`X::~X` mangled C1/D1;
  3. overloads by normalised signature (`byte`/`ushort`/`uint`/`__int*` → Itanium spellings, whitespace, `const`, `&`→`*`, template arguments ignored);
  4. the `Hardcoded_` prefix stripped;
  5. libc names via the `dlsym` fallback.
- Emit the **mangled** name whenever the demangled one is ambiguous.
- **Generated hook sites**, each with a wildcarded `rel32` and a uniqueness check across all ELFs given:
  - `Hardcoded_InternalPatchLocation`: the `call bootstrapLua()`;
  - `Hook-SDL_GL_SwapWindow()-Call`.
- `Hardcoded_InternalLuaState`: `Symbol=g_lua`. `Hardcoded_malloc`/`free`: `Symbol=malloc`/`free`.
- `Hardcoded_luaL_openlibs` keeps `Unsupported=1`.
- **Report:** the unmatched names grouped as inlined / static / Windows-only. Hook sites aren't counted, because they're EEex-repo work.
  - Statics that **LuaBindings or EEex dereference at load** get hand Linux patterns in `scripts/linux_db_manual.ini`, which the script appends.
  - Every other unmatched name goes into a written known-missing list in as-built. EEex logs those as `Binding pattern [...] missing`.
- **pixi** `gen-linux-db` = `python scripts/generate_linux_db.py "$WIN_DB" "$GAME_EXE" > "$GAME_DIR/InfinityLoaderLinux.db"`.

### 8. Linux config file names
- `infinity_loader_common.cpp:946,979-980` and `crash_handler.cpp:28`: `#ifdef _WIN32` `"InfinityLoader.ini"`/`".db"`, `#else` `"InfinityLoaderLinux.ini"`/`".db"`. The names go through two full-literal macros in `infinity_loader_common_types.h`: `IL_INI_NAME`, which is `TEXT("InfinityLoader.ini")` on Windows and `TEXT("InfinityLoaderLinux.ini")` on Linux, and `IL_DB_NAME` to match. They are never a stem pasted into `TEXT()`: Windows builds with `CharacterSet=Unicode`, so `TEXT(x)` is `L##x`, and `TEXT(STEM ".ini")` would become `LSTEM`. The log string at `crash_handler.cpp:251` follows.
- `run_e2e.py`: when `ENV == "linux"`, the scenario's `InfinityLoader.ini`/`.db` are copied under the Linux names. The `check.py` files that read the INI take the name from `hooks`.
- **Delete Phase 3's Linux-only cache keys.** Use `CachedAddress(es)`/`CachedExeTime` on both platforms (Linux values stay image-relative), and delete the `CACHED_*` key macros in `ini_util.hpp`. The `ENV == "linux"` key choices in `external`, `pattern-list`, `cache-mtime`, `extra-dbs`, `pattern-ops` and `symbol` `check.py` go too. `tests/unit/ini_util_test.cpp` uses `CachedAddress(es)` literals and loses its `#ifdef _WIN32` key choice (lines 106-111). The `symbol` checks on the *values* (image-relative, `fclose` uncached) stay.
- `README.md` (Linux use): the stage, plus `InfinityLoaderLinux.ini`/`.db` in the game dir.

### 9. Build and test wiring
- **`CMakeLists.txt`:**
  - delete `IL_UNPORTED` and the `OPTIONAL` install keyword;
  - LuaBindings/EEex sources: `list(FILTER … EXCLUDE REGEX "/Generated/")`, then add `Generated_linux/*.cpp`, with include dirs `_generated_linux`;
  - add `__thiscall=`, `__forceinline=…` and `GLEW_NO_GLU` to the compile definitions;
  - add `profiler_assembly.S`;
  - include the SDL 2.0.4 headers (EEex only);
  - `-O1` on `LuaBindings` `EEexLua_generated.cpp` if `-O2` exceeds the 16 GB runner, recorded in as-built;
  - keep both modules `EXCLUDE_FROM_ALL` under `IL_COVERAGE`.
- **Scenarios:**
  - `bindings`, `bindings-luajit`: drop `skip = ["linux"]`.
  - `bindings`: add an `open_eeex` check (`EEex_OpenLuaBindings("EEex")`). It must pass on Windows CI first, the baseline. If EEex's `InitBindings` can't run against the stand-in, drop the check and note it; the game gate covers it.
- **CI `linux` job:** nothing new. `pixi run test` now builds and stages both modules.
- **New `tests/game/`** (manual gate, not CTest):
  - `InfinityLoaderLinux.ini`: `ExeNames=baldursgate,baldursgateii,icewinddale`, `LuaPatchMode=INTERNAL`, `ScriptFolder=IL_game_test`, `LogFile`;
  - `IL_game_test/EEex_Main.lua`, using `il_check.lua`. It:
    - opens `LuaBindings` and `EEex`;
    - asserts `CGameSprite.sizeof == 0x5370` and `CDerivedStats.sizeof == 0xca0`;
    - asserts that `EEex_GetPatternMap()` has `CGameSprite::MakeLocal`, `g_pBaldurChitin` and `bootstrapLua`'s hook;
    - reads `g_lua` through the bindings;
    - **`long` returns:** fills a zeroed `CDerivedStats` userdata, sets one stat field to -5 and reads it back through `GetAtOffset` as -5 (the stat id comes from the Linux disassembly of the `GetAtOffset` switch);
    - calls `EEex.OpenDebugWindow()`, which patches the swap call now and draws from the first frame;
    - writes `result.txt`.
- **pixi `install-game`:** copy `build/stage/EEex/loader/{*,Lua52/*,v2.7.3.0/*}` and `tests/game/*` flat into `$GAME_DIR`. **pixi `run`:** `cd "$GAME_DIR" && ./InfinityLoader`, depending on `install-game`. Neither task overwrites a Windows file: all the names differ.

### 10. Docs
- `README.md`: one line each for `gen-bindings`, `gen-linux-db` and `run`.
- `master-plan.md`: tick Phase 4, and fix Verification 6 (separate Linux files).
- `phase-4.md` "As built":
  - the spike results;
  - the error-count trajectory;
  - the hidden-return list;
  - the inlined reimplementations;
  - the known-missing pattern list;
  - the layout table;
  - the game-gate log.

## Commits (on `linux-port`, using the `commit` skill)
1. `docs(plan): add detailed Phase 4 plan`, for step 1.
2. `port: generate Itanium bindings for v2.7.3.0`, for step 3 plus the generated output. Check: the Windows regeneration diff is empty.
3. `port: build LuaBindings and EEex on Linux`, for steps 4, 8 and 9 (without `tests/game`). Check: the full Linux suite, including `bindings*`, plus Windows and Wine CI.
4. `port: ImGui debug window in the Linux game window`, for step 5.
5. `test: lock v2.7.3.0 layouts and generate the Linux db`, for steps 6 and 7 and `tests/game/`.
6. `docs(plan): record Phase 4 as built`, after the gate.

## Gate (verification)
1. **The Windows output hasn't moved.**
   - Regenerate with the `.bat` arguments on Linux and diff against the committed `Generated/` and `_generated/` files: empty.
   - `git diff master -- '*.vcxproj'`: empty.
   - CI `windows` and `wine` are green, with the 1c table unchanged.
2. **`pixi run test` on Linux** (Deck and CI): the Phase 3 table, plus `bindings` and `bindings-luajit` passing. The only exclusions are `winmain-hook` and `unit/loader`. `layout_v2.7.3.0` compiles.
3. **`pixi run check-deps`:** `libLuaBindings.so` and `libEEex.so` NEED only glibc, `libgcc_s` and our libs, with a `$ORIGIN` RUNPATH.
4. **`scripts/elf_layout_facts.py`** against all three games: 0 vtable mismatches, and the regenerated `static_assert` file is identical.
5. **`pixi run gen-linux-db`:** at least 512 matched names on each game. The emitted db is identical across the three (it is name-based). Every unmatched name is on the written list.
6. **The gate bites** (throwaway edits, each must FAIL):
   - drop the `long double` fixup → `layout_v2.7.3.0`;
   - drop the `long` → `int` fixup → the game gate's `GetAtOffset` check;
   - write a Linux cache value under a wrong key or absolute → `external`/`symbol` run 2;
   - drop the D0 slot → `elf_layout_facts.py`;
   - break a `Symbol=` → the game gate's pattern check;
   - remove `extern "C"` from `InitBindings` → `bindings`.
7. **Game** (manual, for BGEE GOG, BG2EE, and IWD:EE through Steam's `<dir>/InfinityLoader %command%`), using `pixi run run`:
   - `result.txt` is all PASS;
   - the game reaches the main menu, and exits cleanly when quit;
   - the debug window draws over the game and takes mouse input;
   - `il.log` has no `[!]` line except the known-missing list;
   - the Windows `InfinityLoader.ini`/`.db` and `EEex_scripts` are byte-unchanged afterwards (sha256 before and after).
8. **`sceptical-validator`** until PASS, then the as-built notes.

## Risks
- **Generator determinism/portability:** the spike's step 1 settles it before any edit.
- **Hidden-return list completeness:** a missed function returns garbage at runtime only when called. The grep is mechanical, and each entry is checked against one disassembled call site.
- **Tail padding:** GCC reproduces Itanium reuse only if the generated base is non-POD. Fields listed in `static_assert` are guaranteed; others rely on the sizeof table.
- **Lua errors `longjmp` across C++ frames** (the game's Lua is C). On Linux this skips destructors in EEex's `lua_CFunction`s, which MSVC doesn't. It leaks; it doesn't crash. Record it; don't fix it.
- **ImGui 1.92.8 against SDL 2.0.4:** the backend may need APIs newer than 2.0.4. The spike's step 3 decides. The fallback is a pinned older backend file.
- **A call-site patch on `SDL_GL_SwapWindow`:** fragile if a future patch inlines it. The generated pattern fails loudly.
- **Steam:** `%command%` can be a wrapper chain. The loader ignores its own argv and runs `ExeNames` from the cwd, which Steam sets to the game dir. It is tested once on IWD:EE.
- **`EEexLua_generated.cpp` (14 MB):** compile time and RAM. Mitigation: `-O1` on that file.

## Not in Phase 4 (deliberately)
- EEex's Lua SysV port and its 199 `Hook-*` and 59 `Data-*` Linux patterns: the Bubb13/EEex repo.
- The shipped Linux INI/db and the EEex installer changes: the EEex repo.
- v2.6.6.0 and PSTEE on Linux.
- Linux `profiler.db`/`function_names.db` generation.
- Consuming input events that ImGui doesn't capture, beyond the mouse/keyboard filter.
- Packaging and release (Phase 5).

## As built
Commits: `1593109` (plan), `29e4c26` (generator + Linux outputs), `c94aff8` (build, EEex branches, file names, **and the debug window**, so planned commit 4 was folded into 3), `21405cd` (layout lock, Linux db, game gate).

### Spike
- The generator runs on Linux in about 10 s. The big `.cpp` is not byte-reproducible: its line *order* changes from run to run even with `PYTHONHASHSEED=0`, but its sorted line set is stable. With seed 0 it has 1297 more `VariableArray` getReference/set lines than the committed Windows copy. So the Windows check compares sorted lines for the big `.cpp`, and bytes for everything else.
- GCC errors went from 2383 (on top of `__builtin_offsetof`) to 109 to 0. The remaining kinds were:
  - GCC's eager name lookup in templates (`Dependent<T, CObList>::type` in `CTypedPtrList`);
  - template static members, which need `template<>`;
  - no implicit fn-ptr → `void*` conversion (`tolua_pushusertype` cast).
- ImGui 1.92.8's SDL2 backend builds against the SDL 2.0.4 headers. Every SDL function it calls is in the game's `.symtab`, but none is exported dynamically, so `sdl_via_symbols.h` resolves 45 functions with `FindExeSymbol`. libsdl.org timed out, so the pinned tarball comes from the GitHub release archive.

### Deviations found while building
- **Windows generated headers did change,** on purpose: the preludes' `#ifdef _WIN32` include guards, the `Dependent` template and `manual_types.txt`'s `Dependent<T, CObList>::type`. MSVC compiles them to the same layout. Everything else from the Windows regeneration is identical: bytes, or sorted lines for the big `.cpp`.
- **`long double` also reached LuaProvider52's `lua_TValue`** (32 bytes instead of 16). That crashed the `bindings` scenario in `luaH_get`. It is now `double` there too, with a `static_assert(sizeof(lua_TValue) == 16)`.
- **SysV returns:** `fixup_linux.py` gives four functions a SysV `*_SysV` engine pointer, and their MSVC-shaped wrappers forward to it:
  - `CInfinity::ScreenToViewport`, `ScreenToWorld` and `CSearchBitmap::GetNearestOpenSquare`: `CPoint` comes back in rax;
  - `CAIScriptFile::ParseObjectType`: sret before `this`.

  `CChitin::GetVersionString` is static, with sret in `rdi`, so it already matches MSVC. Of the 12 inlined functions only `CGameSprite::GetActiveStats` has a body (`shortcut:` comment in `fixup_linux.py`). The other 11 log as missing patterns.
- **Layouts that differ, found by `elf_layout_facts.py`:**
  - The Linux engine packs 12 file-format `CRes` subclasses (`CResArea` … `CResWorldMap`): their members start at 0x52, right after CRes's data. `fixup_linux.py` sets `pack = 1` on them; `CResItem::pAbilities` at 0x52 is asserted.
  - GCC puts `CGameAIBase::ClearActions` after `UpdateTarget`/`AddAction`/`AddEffect`; MSVC puts it before. `fixup_linux.py` moves it.
  - `CScreenConnection` (multiplayer, unused by EEex) is 16 bytes larger on Linux. It is a `shortcut:` exemption in the script, not an assert.
  - Classes without an ELF vtable (e.g. `IDPProvider`) can't be slot-checked.
- **Layout lock:** 59 `sizeof` and 12 offset asserts, identical on BGEE and BG2EE, with 0 vtable mismatches. The asserts are in `tests/unit/layout_v2.7.3.0.cpp`, built by the `layout_v2.7.3.0` target in `all`.
- **Hardcoded_\* sections live in the INI, not the db** (`findINICategoryPattern(iniPath(), …)`). `generate_linux_db.py --ini` prints them, and `gen-linux-db` appends them to the freshly installed `InfinityLoaderLinux.ini`.
- **Patterns have no wildcards.** The generated call-site patterns are the shortest unique byte run that ends in the call's `E8`, so they don't depend on the call target:
  - `Hardcoded_InternalPatchLocation` = `1C4D03E867F64900E8`, ADD 8;
  - `Hook-SDL_GL_SwapWindow()-Call` = `00488B8010020000488B7820E8`, ADD 12.
- **The Linux db** needs EEex's `eeex_scripts/extra_pattern_dbs/*.db` too (`CRes::Demand`, `CResFont::GetFont`, `CChitin::OnResizeWindow`). `Unsupported=1` sections (`Hardcoded_luaL_openlibs`) are copied through.
  - 515 of the main db's names match, plus 3 from the extra db: 518 `Symbol=` entries. The db is identical for BGEE and BG2EE.
  - No `linux_db_manual.ini` was needed: nothing that loads dereferences the statics.
- **The game's Lua has no `io` library** (`luaopen_io` isn't linked in). So the game gate prints `IL_GAME PASS/FAIL <check>` and `IL_GAME DONE` to `il.log` instead of writing `result.txt`, and doesn't use `il_check.lua`.
- **`CGameSprite::MakeLocal`** in the pattern map is EEex's own export, not a db name, so the `patterns` check uses `CRes::Demand` instead.
- **`g_lua` isn't read through the bindings** (there is no binding for it). The `patterns` check asserts `Hardcoded_InternalLuaState` instead, and a wrong `g_lua` would already fail every check, because the script runs in that state.
- **Not done:** the `bindings` scenario's optional `open_eeex` check. The game gate opens EEex for real.
- **Plan step 8** kept the `CACHED_*` macros in `ini_util.hpp`, now one name per key on both platforms, instead of deleting them.

### Known-missing patterns (logged as `Binding pattern [...] missing`, 45 per module at load)
- **Inlined:** `C2DArray::Construct`, `CAIAction::operator=`, `CAIObjectType::operator==`, `CAITrigger::Construct(CAITrigger*)`, `CAbilityId::Construct`, `CButtonData::Construct`, `CGameArea::GetNearest`, `CGameObject::InControl`, `CGameSprite::ReadySpell`, `CInfGame::SetIconIndex`, `CMessageStartVEF::Construct`, `CResHelper<CResCRE,1009>::SetResRef`, `CVariable::Construct`, `CVidBitmap::SetResRef`, `CGameEffect::Construct`.
- **File-static:** `CompareCResByTypeThenName`, `stopEditCapture`, `capture`, `fingerDown`, `g_keywords`, `g_letters`, `gl`, `lang`, `menuLength`, `menuStack`, `menus`, `nextStackMenuIdx`, `numMenus`, `optionsHaveChanged`, `resources`, `tooltip`, `transition`, `yyRuleInfo`, `yy_*`, `applycolor`, `drawLetters`, `l_log_print`, `panic`, `wordwrap`. The tolua statics are also unmatched, but LuaBindingsCore has its own copies: `Hardcoded_tolua_bnd_*`, `class_*_event`, `module_*_event`, `mapinheritance`, `mapsuper`.
- **Windows-only, or not linked:** `OpenIniFile`, `SDL_GetDisplayForWindow`, `d3d`, `DrawReadPixels_DX`, `bsearch`.
- **A hook site** (EEex-repo work): `CGameSprite::SetCurrAction()-LastCall`.
- Also `[!][EEex.dll] LoadFunctionNames() - Error opening function_names.db`, which is the Windows-only profiler db.

### Gate results
1. **Windows:** the regeneration check matches as described above, and `git diff master -- '*.vcxproj'` is empty. Windows/Wine CI still has to run on this branch.
2. **`pixi run test`:** 100 %. `bindings` and `bindings-luajit` pass, `unit/ini_util` XFAILs as before, and `winmain-hook` is skipped. `layout_v2.7.3.0` compiles.
3. **`check-deps`:** OK, 10 ELFs.
4. **`elf_layout_facts.py`:** BGEE, BG2EE and IWD:EE (Steam) all give 0 mismatches and the same asserts.
5. **`gen-linux-db`:** 515 + 3 matched on each game, and the db is identical for all three.
6. **Gate bites:** each throwaway edit failed as expected.

   | Throwaway edit | Result |
   |---|---|
   | `long double` back in `CGameSprite` | `layout_v2.7.3.0` fails 3 asserts |
   | `long` `GetAtOffset` (header + wrapper) | game `long_return` FAIL: 4294967291 |
   | wrong `CachedAddress` key | `external` and `symbol` FAIL |
   | `CGameObject` D0 slot dropped | `elf_layout_facts.py` exits 1 (3 classes) |
   | broken `Symbol=g_pBaldurChitin` | init fails, no `IL_GAME DONE` |
   | no `extern "C"` on `InitBindings` | `bindings` FAIL |

7. **Game:** run headless here, 20 s, then killed.
   - BGEE (GOG), BG2EE and IWD:EE (Steam folder, run directly; its `steam_appid.txt` keeps it from restarting through Steam): 6/6 `IL_GAME PASS` plus `DONE` (`open_luabindings`, `open_eeex`, `layouts`, `patterns`, `long_return`, `debug_window`).
   - The Windows `infinityloader.ini`/`.db` and `eeex_scripts` have the same sha256 before and after (IWD:EE has only `eeex_scripts`, so it uses BGEE's Windows db).
   - **Still to do by hand:** the main menu, a clean quit, and the debug window drawing and taking mouse input. Also IWD:EE started from Steam with `<dir>/InfinityLoader %command%`.
