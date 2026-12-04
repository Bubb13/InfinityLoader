import configparser
import os
import re

cached_exe_time = None


def exe_time(d):
    ini = configparser.ConfigParser(interpolation=None, strict=False)
    ini.read(d / "InfinityLoader.ini")
    return ini.get("Auto-Generated", "CachedLinuxExeTime" if ENV == "linux" else "CachedExeTime", fallback=None)


def between_runs(d):
    # A poisoned cache that run 2 must ignore, because the exe changed since it was written.
    global cached_exe_time
    cached_exe_time = exe_time(d)
    db = d / "InfinityLoader.db"
    key = "CachedOffset" if ENV == "linux" else "CachedAddress"
    text, n = re.subn(rf"{key}=\d+", f"{key}=12345", db.read_text())
    if n != 1 or not cached_exe_time:
        return [f"run 1 cached {n} addresses and the exe time {cached_exe_time}"]
    db.write_text(text)
    exe = next(p for p in (d / "il_target.exe", d / "il_target") if p.exists())
    st = exe.stat()
    os.utime(exe, ns=(st.st_atime_ns, st.st_mtime_ns + 10**10))


def check(d, env):
    if cached_exe_time and exe_time(d) == cached_exe_time:
        return ["CachedExeTime was not updated after the exe changed"]
    return []
