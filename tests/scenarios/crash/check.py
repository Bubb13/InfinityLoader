def check(d, env):
    dumps = [d / "InfinityLoader_Crash" / f"InfinityLoader_Crash_0_{k}.dmp" for k in ("big", "small")]
    return [f"{p.name} missing or empty" for p in dumps if not p.exists() or p.stat().st_size == 0]
