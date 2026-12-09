def check(d, env):
    # Where the loader's shim sends the line is not checked: after detaching from the console its fprintf(stderr)
    # doesn't reach il.log here.
    return ["the log call ran the target's own il_log: target_log.txt exists"] if (d / "target_log.txt").exists() else []
