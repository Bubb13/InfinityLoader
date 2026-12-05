"""Behavioural test suite: runs every tests/scenarios/<name>/ against a built loader.

Usage: run_e2e.py <stage_loader_dir> <bin_dir> [-k NAME]
  stage_loader_dir  the staged EEex/loader dir (loader, its DLLs, Lua52/, LuaJIT/, v2.7.3.0/)
  bin_dir           the test binaries: il_target*, unit_*, the Lua library, app-local runtime DLLs
  -k NAME           a scenario, or unit/<test>
Set WINE to run Windows binaries under Wine, IL_E2E_KEEP=1 to keep passing scenario dirs (build/e2e/<name>/),
IL_E2E_OUT to put those dirs elsewhere.

Each scenario dir gets the top-level files of stage_loader_dir, its scenario.toml `stage_dirs`, bin_dir, the
shared il_check.lua and the scenario's own files. The loader always exits 0 and waits for a key on error, so
only the files it leaves behind are judged. See .claude/plans/phase-1c.md for the scenario format.
"""
import argparse
import importlib.util
import os
import re
import shutil
import subprocess
import sys
import time
import tomllib
from pathlib import Path

TESTS = Path(__file__).resolve().parent
SCENARIOS = TESTS / "scenarios"
OUT = Path(os.environ.get("IL_E2E_OUT") or TESTS.parent / "build" / "e2e").absolute()  # e.g. on a case-insensitive partition
WINE = os.environ.get("WINE")
ENV = "wine" if WINE else "windows" if os.name == "nt" else "linux"
LOADER = "InfinityLoader" if ENV == "linux" else "InfinityLoader.exe"
LUA_LIB = "libluajit-5.1.so.2" if ENV == "linux" else "lua51.dll"
# The loader's INI/db names (IL_INI_NAME/IL_DB_NAME); scenarios keep the Windows names and are renamed when staged.
INI, DB = ("InfinityLoaderLinux.ini", "InfinityLoaderLinux.db") if ENV == "linux" else ("InfinityLoader.ini", "InfinityLoader.db")
LUA52_MAGIC = b"IL-E2E-LUA52-1\0\0"  # il_target_lua52.c's marker; the function pointers start after 3 more
DEFAULTS = {"target": "il_target", "stage_dirs": ["LuaJIT"], "runs": 1, "until": [], "allow_log": [],
            "result": True, "stdout": False, "timeout": 120, "skip": [], "xfail": {}}
RUN_FILES = ("result.txt", "target.txt", "before_patch.txt")


def read(p: Path) -> str:
    return p.read_text(errors="replace") if p.exists() else ""


def lua52_db() -> str:
    # One db section per function of il_lua52_funcs.h, read out of il_target_lua52's marker table.
    names = re.findall(r"^X\((\w+)\)", read(TESTS / "il_lua52_funcs.h"), re.M)
    return "".join(f"\n[Hardcoded_{n}]\nPattern={LUA52_MAGIC.hex().upper()}\nOperations=ADD {40 + 8 * i}, READ QWORD\n"
                   for i, n in enumerate(names))


def prepare(name: str, sc: dict, stage: Path, bin_dir: Path):
    d = OUT / name
    shutil.rmtree(d, ignore_errors=True)
    d.mkdir(parents=True)
    for src in [stage, *(stage / s for s in sc["stage_dirs"]), bin_dir]:
        for f in src.iterdir():
            if f.is_file():
                shutil.copy2(f, d)
    shutil.copy2(SCENARIOS / "_common" / "il_check.lua", d)
    shutil.copytree(SCENARIOS / name, d, dirs_exist_ok=True,
                    ignore=shutil.ignore_patterns("scenario.toml", "check.py", "__pycache__"))
    ini = d / "InfinityLoader.ini"
    ini.write_text(read(ini).replace("[General]\n", f"[General]\nLuaLibrary={LUA_LIB}\n", 1)
                   + read(SCENARIOS / "_base" / f"{sc['target']}.ini"))
    if sc["target"] == "il_target_lua52":
        db = d / "InfinityLoader.db"
        db.write_text(read(db) + lua52_db())
    for old, new in (("InfinityLoader.ini", INI), ("InfinityLoader.db", DB)):
        if (d / old).exists():
            (d / old).rename(d / new)
    hooks = None
    if (SCENARIOS / name / "check.py").exists():
        spec = importlib.util.spec_from_file_location(f"check_{name}", SCENARIOS / name / "check.py")
        hooks = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(hooks)
        hooks.ENV, hooks.INI, hooks.DB = ENV, INI, DB  # between_runs(d) has no env argument
    return d, hooks


def call(hooks, hook: str, *args) -> list[str]:
    if not hasattr(hooks, hook):
        return []
    try:
        return list(getattr(hooks, hook)(*args) or [])
    except Exception as e:  # a hook that trips over a missing file is a failure, not a crash of the suite
        return [f"check.py {hook}(): {type(e).__name__}: {e}"]


def met(d: Path, cond: str) -> bool:
    kind, _, arg = cond.partition(":")
    return (d / arg).exists() if kind == "file" else re.search(arg, read(d / "il.log")) is not None


def kill(p: subprocess.Popen) -> None:
    p.kill()  # natively, the loader's job object (Linux: PR_SET_PDEATHSIG) takes the target with it
    if WINE:  # under Wine it doesn't
        subprocess.run([Path(shutil.which(WINE) or WINE).with_name("wineserver"), "-k"])
    p.wait()


def launch(d: Path, sc: dict) -> list[str]:
    kwargs = {}
    if os.name == "nt":
        # A hidden console of our own: the DLL AttachConsole()s to the loader and shows a MessageBox if that fails.
        si = subprocess.STARTUPINFO(dwFlags=subprocess.STARTF_USESHOWWINDOW, wShowWindow=0)  # SW_HIDE
        kwargs = {"creationflags": subprocess.CREATE_NEW_CONSOLE, "startupinfo": si}
    with open(d / "stdout.txt", "wb") as out:
        p = subprocess.Popen(([WINE] if WINE else []) + [str(d / LOADER)], cwd=d, stdin=subprocess.DEVNULL,
                             stdout=out if sc["stdout"] else None, **kwargs)
        deadline = time.monotonic() + sc["timeout"]
        while p.poll() is None:
            if sc["until"] and all(met(d, u) for u in sc["until"]):
                kill(p)
                return []
            if time.monotonic() > deadline:
                kill(p)
                return [f"still running after {sc['timeout']}s (blocked on an error prompt?)"]
            time.sleep(0.2)
    return [f"until not met: {u}" for u in sc["until"] if not met(d, u)]


def judge(d: Path, sc: dict, hooks) -> tuple[list[str], int]:
    fails = []
    lines = read(d / "result.txt").splitlines()
    if sc["result"]:
        if lines[-1:] != ["DONE"]:
            fails.append("result.txt has no DONE: the script never ran or died")
        fails += [line for line in lines if line.startswith("FAIL")]
        target = dict(line.split(" ", 1) for line in read(d / "target.txt").splitlines() if " " in line)
        for line in lines:
            if line.startswith("EXPECT "):
                _, key, value = line.split(" ", 2)
                if target.get(key) != value:
                    fails.append(f"EXPECT {key}: script has {value}, target.txt has {target.get(key)}")
    # Scenarios waiting for a [!] line exist to produce errors, and the loader logs follow-up [!] lines too.
    if not any(u.startswith("log:") for u in sc["until"]):
        fails += [f"log: {line.strip()}" for line in read(d / "il.log").splitlines()
                  if "[!]" in line and not any(re.search(a, line) for a in sc["allow_log"])]
    return fails + call(hooks, "check", d, ENV), sum(line.startswith("PASS") for line in lines)


def run_scenario(name: str, sc: dict, stage: Path, bin_dir: Path) -> tuple[list[str], int]:
    d, hooks = prepare(name, sc, stage, bin_dir)
    fails = call(hooks, "setup", d)
    passed = 0
    for run in range(1, sc["runs"] + 1):
        if run > 1:
            fails += call(hooks, "between_runs", d)
        for f in RUN_FILES:
            (d / f).unlink(missing_ok=True)
        run_fails = launch(d, sc)
        judged, passed = judge(d, sc, hooks)
        fails += [f"run {run}: {f}" for f in run_fails + judged]
    return fails, passed


def run_unit(name: str, exe: Path, stage: Path, bin_dir: Path) -> tuple[str, str]:
    # A unit test prints `PASS <check>` / `FAIL <check>: <why>` lines and exits with its FAIL count.
    d = OUT / "unit"
    if not d.exists():
        d.mkdir(parents=True)
        # InfinityLoaderCommon.dll, InfinityLoaderUtil.dll and the LuaProvider.dll it imports, the runtime DLLs
        for src in (stage, stage / "Lua52", bin_dir):
            for f in src.iterdir():
                if f.is_file():
                    shutil.copy2(f, d)
    xfail = tomllib.loads(read(TESTS / "unit" / "xfail.toml")).get(name, {})
    try:
        p = subprocess.run(([WINE] if WINE else []) + [str(d / exe.name)], cwd=d, capture_output=True,
                           text=True, errors="replace", timeout=120)
        out, code = p.stdout + p.stderr, p.returncode
    except subprocess.TimeoutExpired as e:
        out, code = str(e.stdout or ""), "timeout"
    fails, xfails, xpasses, passed = [], [], [], 0
    for line in out.splitlines():
        status, _, rest = line.partition(" ")
        check = rest.split(":", 1)[0]
        note = xfail.get(check, {}).get(ENV)
        if status == "PASS":
            passed += 1
            if note:
                xpasses.append(f"XPASS {check}")
        elif status == "FAIL":
            (xfails if note else fails).append(rest + (f" [xfail: {note}]" if note else ""))
    if code != len(fails) + len(xfails):
        fails.append(f"exit code {code} after {len(fails) + len(xfails)} FAIL lines (crashed?)")
    status = "FAIL" if fails else "XPASS" if xpasses else "XFAIL" if xfails else "PASS"
    if status != "PASS":
        print(out)
    return status, "; ".join([f"{passed} checks", *fails, *xpasses, *xfails])


def report(rows: list[tuple[str, str, str]]) -> None:
    width = max(len(r[0]) for r in rows)
    for name, status, detail in rows:
        print(f"{name:<{width}}  {status:<5}  {detail}")
    if summary := os.environ.get("GITHUB_STEP_SUMMARY"):
        with open(summary, "a") as f:
            f.write(f"### Behavioural suite ({ENV})\n\n| Scenario | Result | Detail |\n|---|---|---|\n")
            f.writelines(f"| {n} | {s} | {d.replace('|', '/')} |\n" for n, s, d in rows)


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("stage", type=Path)
    ap.add_argument("bin", type=Path)
    ap.add_argument("-k", dest="only", help="run only this scenario")
    args = ap.parse_args()
    names = sorted(p.parent.name for p in SCENARIOS.glob("*/scenario.toml"))
    units = {f"unit/{p.stem.removeprefix('unit_')}": p for p in sorted(args.bin.glob("unit_*"))
             if p.suffix in ("", ".exe")}
    if args.only:
        if args.only not in names + list(units):
            sys.exit(f"no scenario {args.only!r}; have: {', '.join(list(units) + names)}")
        names = [n for n in names if n == args.only]
        units = {n: p for n, p in units.items() if n == args.only}

    rows, bad = [], False
    shutil.rmtree(OUT / "unit", ignore_errors=True)
    for name, exe in units.items():
        print(f"--- {name}", flush=True)
        status, detail = run_unit(name.removeprefix("unit/"), exe, args.stage, args.bin)
        bad |= status in ("FAIL", "XPASS")
        rows.append((name, status, detail))
    for name in names:
        sc = DEFAULTS | tomllib.loads(read(SCENARIOS / name / "scenario.toml"))
        if ENV in sc["skip"]:
            rows.append((name, "SKIP", f"skip {ENV}"))
            continue
        print(f"--- {name}", flush=True)
        fails, passed = run_scenario(name, sc, args.stage, args.bin)
        note = sc["xfail"].get(ENV)
        status = ("XFAIL" if note else "FAIL") if fails else ("XPASS" if note else "PASS")
        bad |= status in ("FAIL", "XPASS")
        for f in fails:
            print(f"    {f}")
        if status == "FAIL":
            for f in ("il.log", "result.txt", "target.txt", "stdout.txt"):
                print(f"    --- {f}:\n{read(OUT / name / f) or '<missing or empty>'}")
        detail = f"{passed} checks" + (f"; {fails[0]}" if fails else "") + (f" [xfail: {note}]" if note else "")
        rows.append((name, status, detail))
        if status in ("PASS", "XFAIL") and not os.environ.get("IL_E2E_KEEP"):
            shutil.rmtree(OUT / name, ignore_errors=True)

    report(rows)
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
