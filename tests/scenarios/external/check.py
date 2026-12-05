import configparser

MARKER = b"IL-E2E-MARKER-1\0".hex().upper()  # il_target.c's il_marker.magic


def between_runs(d):
    # Break the pattern: run 2 can only pass through the CachedAddress run 1 wrote.
    db = d / DB
    text = db.read_text()
    if "CachedAddress=" not in text:
        return ["run 1 cached no address in the db"]
    db.write_text(text.replace(f"Pattern={MARKER}", f"Pattern={MARKER[:-2]}01"))


def check(d, env):
    # Main.lua runs before Hardcoded_malloc/free resolve, and under Wine their [!] errors never reach the log.
    target = dict(line.split(" ", 1) for line in (d / "target.txt").read_text().splitlines())
    ini = configparser.ConfigParser(interpolation=None, strict=False)
    ini.read(d / INI)
    # Linux caches image-relative offsets, and run 2 has a new base. The -z notext marker gives malloc/free a
    # canonical PLT entry, so il_target's &malloc is inside its image.
    base = int(target["image_base"]) if env == "linux" else 0
    return [f"[{s}] resolved to {got} (+{base}), il_target has {target[k]}"
            for s, k in (("Hardcoded_malloc", "malloc"), ("Hardcoded_free", "free"))
            if (got := ini.get(s, "CachedAddress", fallback=None)) is None or int(got) + base != int(target[k])]
