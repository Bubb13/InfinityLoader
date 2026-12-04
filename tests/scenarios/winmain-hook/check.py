def check(d, env):
    fails = ["the log call ran the target's own il_log: target_log.txt exists"] if (d / "target_log.txt").exists() else []
    # The shim writes to the loader's log; the DLL's output only reaches il.log natively.
    if env == "windows" and "INFO: IL-E2E-SDL-LOG" not in (d / "il.log").read_text(errors="replace"):
        fails.append("il.log lacks the redirected log line")
    return fails
