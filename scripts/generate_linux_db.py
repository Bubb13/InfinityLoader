#!/usr/bin/env python3
"""Writes InfinityLoaderLinux.db for the v2.7.3.0 Linux games to stdout; the names it can't match go to stderr.
With --ini, writes the loader's own [Hardcoded_*] sections instead, which it reads from InfinityLoaderLinux.ini.

usage: generate_linux_db.py <windows .db>... <game ELF>...   (e.g. InfinityLoader.db and EEex's extra_pattern_dbs)
       generate_linux_db.py --ini <game ELF>...

Every symbol-like Windows section becomes `Symbol=<mangled name>` (all the ELFs given share one symbol table: checked).
Hook-*, Data-* and !ExeSwitch-* sections are EEex's Lua hook sites, so they're left out. The loader's own hook sites
and the db's Hook-SDL_GL_SwapWindow()-Call are generated as byte patterns, each checked unique in every ELF's .text.
Needs binutils (pixi: x86_64-conda-linux-gnu-*).
"""
import configparser
import re
import subprocess
import sys
import tempfile
from collections import defaultdict
from pathlib import Path

TOOL = "x86_64-conda-linux-gnu-"
SKIP = re.compile(r"^(Hook-|Data-|!ExeSwitch-)")
RENAMED = {"afxPchNil": "_afxPchNil", "operator_new": "_Znwm"}  # the Windows db's names for Linux symbols
DECLARED = {"CObList::AddTail": "CObject*"}  # the generator's void* is MFC's CObject*
# MSVC spellings in the Windows names -> Itanium demangler spellings, after spaces and `const` are dropped
TYPES = [(r"\bbyte\b", "unsignedchar"), (r"\bushort\b", "unsignedshort"), (r"\buint\b", "unsignedint"),
         (r"\b__int8\b", "char"), (r"\b__int16\b", "short"), (r"\b__int64\b", "longlong"),
         (r"(?<!long)long(?!long)", "int")]  # MSVC's long is 32-bit


def run(*args):
    return subprocess.run(args, check=True, capture_output=True, text=True).stdout


def normalise(name):
    """`Class::Construct(byte, CString const&)` -> `Class::Class(unsignedchar,CString*)`; template arguments dropped."""
    m = re.fullmatch(r"(.*?)(?:\((.*)\))?(?: ?const)?", name)
    base, params = m.group(1), m.group(2)
    while re.search(r"<[^<>]*>", base):
        base = re.sub(r"<[^<>]*>", "", base)
    cls = base.rsplit("::", 1)[0] if "::" in base else ""
    base = re.sub(r"::Construct$", f"::{cls.split('::')[-1]}", base)
    base = re.sub(r"::Destruct$", f"::~{cls.split('::')[-1]}", base)
    if params is None:
        return base, None
    params = params.replace("const", "").replace("&", "*").replace(" ", "")
    while re.search(r"<[^<>]*>", params):
        params = re.sub(r"<[^<>]*>", "", params)
    for pattern, repl in TYPES:
        params = re.sub(pattern, repl, params)
    return base, "" if params == "void" else params


def symbols(elf):
    """(base name -> {address: [mangled]}, (base, params) -> {address: [mangled]}, imported names)."""
    lines = run(TOOL + "nm", "--defined-only", elf).splitlines()
    mangled = [(int(a, 16), n) for a, t, n in (line.split(" ", 2) for line in lines) if t in "TtWwBbDdRrVv"]
    demangled = run(TOOL + "c++filt", *(n for _, n in mangled)).splitlines() if mangled else []
    by_base, by_sig = defaultdict(lambda: defaultdict(list)), defaultdict(lambda: defaultdict(list))
    for (address, name), pretty in zip(mangled, demangled):
        pretty = re.sub(r"^vtable for (.*)", r"\1::VFTable", pretty)
        base, params = normalise(pretty)
        by_base[base][address].append(name)
        by_sig[(base, params)][address].append(name)
    imported = {line.split()[-1].split("@")[0] for line in run(TOOL + "nm", "-u", elf).splitlines()}
    return by_base, by_sig, imported


def binding_params():
    """Pattern name -> the parameter list the generated Linux bindings declare for it (without `this`)."""
    root = Path(__file__).resolve().parents[1]
    out = {}
    for proj in ("LuaBindings", "EEex"):
        header = (root / f"{proj}-v2.7.3.0/headers/{proj}-v2.7.3.0_generated_linux/Baldur_generated.h").read_text()
        pointers = (root / f"{proj}-v2.7.3.0/source/{proj}-v2.7.3.0/Generated_linux/Baldur_generated_internal_pointers.cpp")
        for name, cls, fn in re.findall(r'attemptFillPointer\(TEXT\("([^"]+)"\), (?:([\w<>,]+)::)?p_(\w+)\)', pointers.read_text()):
            struct = re.search(rf"\nstruct {re.escape(cls)}(?: : [^\n]*)?\n", header) if cls else None
            start = struct.start() if struct else 0 if not cls else -1
            if start != -1 and (m := re.compile(rf"\*type_{fn}\)\(([^;]*)\);").search(header, start)):
                params = [p.strip() for p in m.group(1).split(",") if p.strip()]
                params = [re.sub(r"\s*\b\w+$", "", p) if p != "..." else p for p in params if not p.endswith("pThis")]
                out[name] = ",".join(params)
    return out


def pick(addresses, base):
    """One mangled name for a single address; for several, the complete-object C1/D1 of a con/destructor."""
    if len(addresses) == 1:
        return min(next(iter(addresses.values())))
    parts = base.split("::")
    wanted = "D1E" if "::~" in base else "C1E" if len(parts) > 1 and parts[-1] == parts[-2] else None
    hits = [n for names in addresses.values() for n in names if wanted and wanted in n]
    return hits[0] if len(hits) == 1 else None


def text_bytes(elf):
    with tempfile.NamedTemporaryFile() as out:
        run(TOOL + "objcopy", "-O", "binary", "--only-section=.text", elf, out.name)
        data = Path(out.name).read_bytes()
    start = int(next(l for l in run(TOOL + "readelf", "-SW", elf).splitlines() if " .text " in l).split()[3], 16)
    return start, data


def call_site_pattern(elfs, callee):
    """[Pattern, Operations] for the one `call <callee>` of each ELF: the shortest unique run of bytes ending in its E8."""
    sites = []
    for elf in elfs:
        found = [int(l.split(":")[0], 16) for l in run(TOOL + "objdump", "-d", "--no-show-raw-insn", "-j", ".text", elf).splitlines()
                 if re.search(rf"\tcall\s+[0-9a-f]+ <{re.escape(callee)}>$", l)]
        if len(found) != 1:
            sys.exit(f"{elf}: {len(found)} calls to {callee}, expected 1")
        start, data = text_bytes(elf)
        sites.append((data, found[0] - start))
    # shortcut: patterns have no wildcards, so a patch that changes the code before the call needs a new one
    for before in range(8, 64):
        prefix = [data[at - before:at + 1] for data, at in sites]
        if len(set(prefix)) != 1:
            sys.exit(f"the {callee} call sites differ between the ELFs")
        if all(data.count(prefix[0]) == 1 for data, _ in sites):
            return f"Pattern={prefix[0].hex().upper()}\nOperations=ADD {before}\n"
    sys.exit(f"no unique pattern for the {callee} call")


def main():
    win_dbs, elfs = [a for a in sys.argv[1:] if a.endswith(".db")], [a for a in sys.argv[1:] if not a.endswith(".db")]
    if elfs[0] == "--ini":
        elfs = elfs[1:]
        # g_lua is the engine's lua_State*; main() calls bootstrapLua() once to create it.
        print("\n".join(["[Hardcoded_InternalLuaState]", "Symbol=g_lua", "", "[Hardcoded_malloc]", "Symbol=malloc", "",
                         "[Hardcoded_free]", "Symbol=free", "", "[Hardcoded_InternalPatchLocation]",
                         call_site_pattern(elfs, "_Z12bootstrapLuav")]))
        return
    tables = [run(TOOL + "nm", "--defined-only", elf) for elf in elfs]
    if any(t != tables[0] for t in tables):
        sys.exit("the ELFs' symbol tables differ: one db can't serve them all")
    by_base, by_sig, imported = symbols(elfs[0])
    declared = binding_params() | DECLARED

    db = configparser.ConfigParser(interpolation=None, strict=False, delimiters=("=",))
    db.optionxform = str
    db.read(win_dbs)
    out = ["; Generated by scripts/generate_linux_db.py for the Linux v2.7.3.0 games; do not edit.", ""]
    missing = []
    for section in db.sections():
        if SKIP.match(section):
            continue
        name = RENAMED.get(section, section.removeprefix("Hardcoded_"))
        base, params = normalise(name)
        addresses = by_sig.get((base, params)) if params is not None else by_base.get(base)
        if (not addresses or len(addresses) > 1) and params is None and section in declared:
            # An overload the Windows name doesn't tell apart: the bindings' declaration does
            addresses = by_sig.get(normalise(f"{name}({declared[section]})"))
        symbol = pick(addresses, base) if addresses else name if name in imported else None
        if symbol is None and db.getboolean(section, "Unsupported", fallback=False):
            out += [f"[{section}]", "Unsupported=1", ""]  # the loaders treat it as optional on both platforms
            continue
        if symbol is None:
            missing.append(section)
            continue
        out += [f"[{section}]", f"Symbol={symbol}"] + (["Operations=ADD 16"] if base.endswith("::VFTable") else []) + [""]

    out += ["[Hook-SDL_GL_SwapWindow()-Call]", call_site_pattern(elfs, "SDL_GL_SwapWindow")]
    print("\n".join(out))
    print(f"{len(missing)} names unmatched (inlined, file-static or Windows-only): {', '.join(missing)}", file=sys.stderr)


if __name__ == "__main__":
    main()
