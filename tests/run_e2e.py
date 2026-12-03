"""End-to-end smoke test: loader -> il_target -> DLL injection -> pattern scan -> LuaProvider -> EEex_Main.lua.

Usage: run_e2e.py <dir>...
The top-level files of every <dir> (loader, its DLLs, the LuaJIT provider + Lua library, il_target) are
copied flat into a temp dir, then tests/fixture/ on top. Set WINE to run Windows binaries under Wine,
IL_E2E_KEEP=1 to keep the temp dir.

The loader always exits 0 and waits for a key on error, so only the files it leaves behind are judged.
"""
import configparser
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

FIXTURE = Path(__file__).resolve().parent / "fixture"
TIMEOUT = 120
MARKER = b"IL-E2E-MARKER-1\0".hex().upper()  # il_target.c's il_marker.magic


def fail(tmp: Path, msg: str) -> None:
    print(f"FAIL: {msg}\n--- temp dir: {tmp}")
    for name in ("il.log", "result.txt", "target.txt"):
        p = tmp / name
        print(f"--- {name}:\n{p.read_text(errors='replace') if p.exists() else '<missing>'}")
    sys.exit(1)


def run_once(tmp: Path, cmd: list[str], wine: str | None) -> None:
    for name in ("result.txt", "target.txt"):
        (tmp / name).unlink(missing_ok=True)

    kwargs = {}
    if os.name == "nt":
        # A hidden console of our own: the DLL AttachConsole()s to the loader and shows a MessageBox if that fails.
        si = subprocess.STARTUPINFO(dwFlags=subprocess.STARTF_USESHOWWINDOW, wShowWindow=0)  # SW_HIDE
        kwargs = {"creationflags": subprocess.CREATE_NEW_CONSOLE, "startupinfo": si}
    try:
        subprocess.run(cmd, cwd=tmp, stdin=subprocess.DEVNULL, timeout=TIMEOUT, **kwargs)
    except subprocess.TimeoutExpired:
        if wine:
            subprocess.run([Path(shutil.which(wine) or wine).with_name("wineserver"), "-k"])  # the job object can't reach Wine's children
        fail(tmp, f"loader still running after {TIMEOUT}s (blocked on an error prompt?)")

    if not (tmp / "il.log").exists():
        fail(tmp, "no il.log: the loader did not start")
    log = (tmp / "il.log").read_text(errors="replace")
    # Under Wine only the loader's own lines reach the log; the DLL's output is lost (no console to attach to).
    if errors := [line for line in log.splitlines() if "[!]" in line]:
        fail(tmp, f"log has errors: {errors}")

    result = (tmp / "result.txt").read_text().split() if (tmp / "result.txt").exists() else []
    target = (tmp / "target.txt").read_text().split() if (tmp / "target.txt").exists() else []
    if result[:1] != ["OK"] or len(result) != 2:
        fail(tmp, "EEex_Main.lua did not report OK")
    if len(target) != 3:
        fail(tmp, "il_target did not run to completion")
    if result[1] != target[0]:
        fail(tmp, f"pattern address {result[1]} != il_marker address {target[0]}")

    # Main.lua runs before Hardcoded_malloc/free resolve, and under Wine their [!] errors never reach the log.
    ini = configparser.ConfigParser(interpolation=None, strict=False)
    ini.read(tmp / "InfinityLoader.ini")
    for section, expected in (("Hardcoded_malloc", target[1]), ("Hardcoded_free", target[2])):
        if (got := ini.get(section, "CachedAddress", fallback=None)) != expected:
            fail(tmp, f"[{section}] resolved to {got}, il_target has {expected}")


def main() -> None:
    if len(sys.argv) < 2:
        sys.exit(__doc__)

    wine = os.environ.get("WINE")
    windows = os.name == "nt" or bool(wine)
    tmp = Path(tempfile.mkdtemp(prefix="il_e2e_"))

    for d in sys.argv[1:]:
        files = [f for f in Path(d).iterdir() if f.is_file()]
        if not files:
            sys.exit(f"no files in {d}")
        for f in files:
            shutil.copy2(f, tmp)
    shutil.copytree(FIXTURE, tmp, dirs_exist_ok=True)

    ini = tmp / "InfinityLoader.ini"
    lua_lib = "lua51.dll" if windows else "libluajit-5.1.so.2"
    ini.write_text(ini.read_text().replace("[General]\n", f"[General]\nLuaLibrary={lua_lib}\n", 1))

    loader = str(tmp / ("InfinityLoader.exe" if windows else "InfinityLoader"))
    cmd = [wine, loader] if wine else [loader]

    run_once(tmp, cmd, wine)

    # Break the pattern: the second run can only pass through the CachedAddress the first run wrote.
    db = tmp / "InfinityLoader.db"
    if "CachedAddress=" not in db.read_text():
        fail(tmp, "the first run cached no address")
    broken = db.read_text().replace(f"Pattern={MARKER}", f"Pattern={MARKER[:-2]}01")
    if broken == db.read_text():
        fail(tmp, "could not find the marker pattern in the db to break it")
    db.write_text(broken)
    run_once(tmp, cmd, wine)

    print("PASS" + (f" (kept {tmp})" if os.environ.get("IL_E2E_KEEP") else ""))
    if not os.environ.get("IL_E2E_KEEP"):
        shutil.rmtree(tmp)


if __name__ == "__main__":
    main()
