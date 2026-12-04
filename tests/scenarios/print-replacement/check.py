def check(d, env):
    if env != "windows":  # the DLL's output only reaches il.log natively
        return []
    log = (d / "il.log").read_text(errors="replace")
    return [f"il.log lacks {s!r}" for s in ("IL>IL-E2E-PRINT", "Unable to convert arg 2 a table") if s not in log]
