def check(d, env):
    log = (d / "il.log").read_text(errors="replace")
    return [] if "[InfinityLoader.exe]" in log else ["il.log has no loader lines"]
