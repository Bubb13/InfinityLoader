import configparser


def between_runs(d):
    # Break the C++ name: run 2 can only pass through the offsets run 1 cached, at a new base (ASLR).
    db = d / DB
    text = db.read_text()
    if text.count("CachedAddress=") != 3:
        return [f"run 1 cached {text.count('CachedAddress=')} offsets, not 3 (libc's fclose must stay uncached)"]
    db.write_text(text.replace("Symbol=il::sym()", "Symbol=il::nope()"))


def check(d, env):
    db = configparser.ConfigParser(interpolation=None, strict=False)
    db.read(d / DB)
    fails = [f"[{s}] cached {v}, not an image offset" for s in ("IL_Sym", "IL_SymC", "IL_SymOps")
             if (v := db.getint(s, "CachedAddress", fallback=2**32)) >= 2**32]
    if db.has_option("IL_Libc", "CachedAddress"):
        fails.append("[IL_Libc] cached libc's fclose, which moves with libc")
    return fails
