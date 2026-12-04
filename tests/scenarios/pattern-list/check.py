LIST = "494C2D4532452D4C4953542D31000000"


def between_runs(d):
    # Break the pattern: run 2 can only pass through the CachedAddresses run 1 wrote.
    db = d / "InfinityLoader.db"
    text = db.read_text()
    if ("CachedOffsets=" if ENV == "linux" else "CachedAddresses=") not in text:
        return ["run 1 cached no addresses in the db"]
    db.write_text(text.replace(f"Pattern={LIST}", f"Pattern={LIST[:-2]}01"))
