def check(d, env):
    if env == "linux":  # no minidumps: DumpCrashInfo writes a backtrace into the log it copies
        log = d / "InfinityLoader_Crash" / "InfinityLoader_Crash_0.log"
        text = log.read_text(errors="replace") if log.exists() else ""
        return [f"{log.name} lacks {s!r}" for s in ("Crash detected", "il_target(") if s not in text]
    dumps = [d / "InfinityLoader_Crash" / f"InfinityLoader_Crash_0_{k}.dmp" for k in ("big", "small")]
    return [f"{p.name} missing or empty" for p in dumps if not p.exists() or p.stat().st_size == 0]
