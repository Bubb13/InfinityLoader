def check(d, env):
    return ["NoCache sections got a CachedAddress"] if "Cached" in (d / "InfinityLoader.db").read_text() else []
