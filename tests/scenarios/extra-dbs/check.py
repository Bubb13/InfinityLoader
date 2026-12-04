def check(d, env):
    key = "CachedOffset" if env == "linux" else "CachedAddress"
    if f"{key}=" not in (d / "scripts" / "extra_pattern_dbs" / "x.db").read_text():
        return [f"x.db got no {key}"]
    return []
