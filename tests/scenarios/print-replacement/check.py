def check(d, env):
    if env != "windows":  # the DLL's output only reaches il.log natively
        return []
    log = (d / "il.log").read_text(errors="replace")
    # Not "arg 2 a table": the type name is wrong (lua_typename() gets the arg index), see phase-1c.md "As built".
    return [f"il.log lacks {s!r}" for s in ("IL>IL-E2E-PRINT", "Unable to convert arg 2 a ") if s not in log]
