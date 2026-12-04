def check(d, env):
    if env != "windows":  # the DLL's output only reaches il.log natively
        return []
    log = (d / "il.log").read_text(errors="replace")
    return [f"il.log lacks {s!r}" for s in ("IL-E2E-LOG-EXPORT", "IL-E2E-LOGV abc 7") if s not in log]
