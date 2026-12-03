"""Builds the stand-in targets into build/test with the MSVC on PATH (a VS x64 developer shell).
Windows only: Phase 3 builds the Linux targets with CMake."""
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "build" / "test"
OBJ = OUT / "obj"  # keeps .obj files out of the dir run_e2e.py copies into every scenario
# GUI subsystem: no inherited console, like the game, so the DLL's AttachConsole() works.
# Fixed base, like the game: the pattern cache stores absolute addresses.
GUI = ["/link", "/SUBSYSTEM:WINDOWS", "/ENTRY:mainCRTStartup", "/DYNAMICBASE:NO"]


def cl(*args) -> None:
    # /MT: &malloc must be a link-time constant (a dllimport isn't), like the game's static CRT.
    subprocess.run(["cl", "/nologo", "/O2", "/MT", *map(str, args)], cwd=OBJ, check=True)


def main() -> None:
    OBJ.mkdir(parents=True, exist_ok=True)
    cl(ROOT / "tests" / "il_target.c", f"/Fe{OUT / 'il_target.exe'}", *GUI)


if __name__ == "__main__":
    main()
