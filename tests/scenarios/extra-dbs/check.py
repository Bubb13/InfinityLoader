def check(d, env):
    if "CachedAddress=" not in (d / "scripts" / "extra_pattern_dbs" / "x.db").read_text():
        return ["x.db got no CachedAddress"]
    return []
