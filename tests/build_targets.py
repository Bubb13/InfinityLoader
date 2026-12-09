"""Builds the stand-in targets and the unit tests into build/test with the MSVC on PATH (a VS x64 developer shell).
Windows only: Phase 3 builds the Linux targets with CMake."""
import io
import subprocess
import sys
import tarfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "build" / "test"
OBJ = OUT / "obj"  # keeps .obj files out of the dir run_e2e.py copies into every scenario
# GUI subsystem: no inherited console, like the game, so the DLL's AttachConsole() works.
# Fixed base, like the game: the pattern cache stores absolute addresses.
GUI = ["/link", "/SUBSYSTEM:WINDOWS", "/ENTRY:mainCRTStartup", "/DYNAMICBASE:NO"]
LUA_URL = "https://www.lua.org/ftp/lua-5.2.4.tar.gz"  # the version LuaProvider52's struct copies match
LUA_SHA256 = "b9e2e4aad6789b3b63a056d442f7b39f0ecfca3ae0f1fc0ae4e9614401b69f4b"
LUA = OUT / "lua-5.2.4"

sys.path.insert(0, str(ROOT / "scripts"))
from windows_ci_prereqs import download  # noqa: E402


def cl(*args, crt="/MT", opt="/O2") -> None:
    # /MT: &malloc must be a link-time constant (a dllimport isn't), like the game's static CRT.
    subprocess.run(["cl", "/nologo", opt, crt, *map(str, args)], cwd=OBJ, check=True)


def ml64(name: str) -> Path:
    obj = OBJ / f"{name}.obj"
    subprocess.run(["ml64", "/nologo", "/c", f"/Fo{obj}", ROOT / "tests" / f"{name}.asm"], check=True)
    return obj


def lua_sources() -> list[Path]:
    if not LUA.exists():
        with tarfile.open(fileobj=io.BytesIO(download(LUA_URL, LUA_SHA256))) as tf:
            tf.extractall(OUT, filter="data")
    return [p for p in (LUA / "src").glob("*.c") if p.name not in ("lua.c", "luac.c")]


def main() -> None:
    OBJ.mkdir(parents=True, exist_ok=True)
    patch_site = ml64("il_patch_site")
    cl(ROOT / "tests" / "il_target.c", patch_site, ml64("il_log_site"), f"/Fe{OUT / 'il_target.exe'}", *GUI)
    # LUA_COMPAT_ALL: like Lua 5.2's own makefile.
    cl("/DLUA_COMPAT_ALL", f"/I{LUA / 'src'}", ROOT / "tests" / "il_target_lua52.c", *lua_sources(),
       patch_site, f"/Fe{OUT / 'il_target_lua52.exe'}", *GUI)
    # Unit tests: InfinityLoaderDLL's flags (InfinityLoaderDLL.vcxproj), /MD to share the CRT heap with
    # InfinityLoaderCommon.dll, whose functions take and fill std::wstrings. /Zi /DEBUG /Od: a PDB whose lines
    # match the source, for the coverage step.
    inc = ["InfinityLoaderDLL/source/InfinityLoaderDLL", "InfinityLoaderDLL/headers/InfinityLoaderDLL",
           "InfinityLoaderCommon/headers/common", "InfinityLoaderCommon/source/common", "tests/unit"]
    for test in (ROOT / "tests" / "unit").glob("*_test.cpp"):
        cl("/Zi", "/std:c++20", "/permissive-", "/EHsc", "/DUNICODE", "/D_UNICODE", "/DSHARED_MEMORY_DLL_HOST",
           "/D_CRT_SECURE_NO_WARNINGS", *(f"/I{ROOT / i}" for i in inc), test,
           f"/Fe{OUT / ('unit_' + test.stem.removesuffix('_test') + '.exe')}",
           "/link", "/DEBUG", *(ROOT / "x64" / "Release" / f"{lib}.lib" for lib in ("InfinityLoaderCommon", "InfinityLoaderUtil")),
           "version.lib", "user32.lib", crt="/MD", opt="/Od")  # Util, version, user32: loader_test links InfinityLoader.exe's code


if __name__ == "__main__":
    main()
