LINE = "Failed to find any of the executables defined by [General].ExeNames"


def check(d, env):
    fails = [] if any(LINE in (d / f).read_text(errors="replace") for f in ("il.log", "stdout.txt") if (d / f).exists()) \
        else [f"neither il.log nor stdout.txt has {LINE!r}"]
    return fails + (["target.txt exists: a target ran"] if (d / "target.txt").exists() else [])
