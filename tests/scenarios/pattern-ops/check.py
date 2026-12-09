def check(d, env):
    return ["NoCache sections got a CachedAddress"] if "Cached" in (d / DB).read_text() else []
