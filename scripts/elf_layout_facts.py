#!/usr/bin/env python3
"""Checks the generated Linux (Itanium) bindings against a v2.7.3.0 game ELF and writes tests/unit/layout_v2.7.3.0.cpp.

usage: elf_layout_facts.py <elf> <generated Baldur_generated.h> <out.cpp>

- sizeof: every `mov $N,%edi; call operator new(unsigned long)` followed by a call to X's constructor gives X -> N.
- vtables: each generated class's virtual_* stubs (its primary base's, then its own) must name the ELF's _ZTV<X> slots,
  in order. Exits 1 on any mismatch; the static_assert file is written only when there is none.
Needs binutils (pixi: x86_64-conda-linux-gnu-*).
"""
import re
import subprocess
import sys
from collections import defaultdict
from pathlib import Path

TOOL = "x86_64-conda-linux-gnu-"
# Offsets read from the Linux disassembly while planning (phase-4.md, "What the code and binaries dictate").
FIELDS = [("CGameSprite", "m_derivedStats", 0x1120), ("CGameSprite", "m_tempStats", 0x1dc0),
          ("CGameSprite", "m_terrainTable", 0x3bf1), ("CGameSprite", "m_targetId", 0x4c08),
          ("CGameSprite", "m_bAllowEffectListCall", 0x4e8c), ("CGameSprite", "m_nVisualRange", 0x52d8),
          ("CGameArea", "m_cInfinity", 0x5c8), ("CInfinity", "nNewX", 0x60), ("CInfinity", "m_fZoom", 0x484),
          ("CGameObject", "m_objectType", 8), ("CDerivedStats", "m_cSequencerList", 0x970),
          ("CResItem", "pAbilities", 0x52)]
# shortcut: the multiplayer screen, unused by EEex, is 16 bytes smaller on Linux; find the field if EEex ever reads it
KNOWN_SIZE_DIFFERENCES = {"CScreenConnection"}


def run(*args):
    return subprocess.run(args, check=True, capture_output=True, text=True).stdout


def sizes(elf):
    """X -> sizeof(X), from `mov $N,%edi; call operator new; mov %rax,...; call X::X()`. A constructor that another
    class's vtable store follows is a base constructor of an inlined derived one, so it doesn't count."""
    lines = run(TOOL + "objdump", "-d", "-C", "--no-show-raw-insn", "-j", ".text", elf).splitlines()
    found = defaultdict(set)
    for i, line in enumerate(lines):
        if not (m := re.search(r"\tmov\s+\$0x([0-9a-f]+),%edi$", line)) or "operator new(unsigned long)" not in lines[i + 1]:
            continue
        j = i + 2
        while re.search(r"\tmov\s+%rax,%r\w+$", lines[j]):
            j += 1
        if not (ctor := re.search(r"\tcall .*<(\w+)::(\w+)\(", lines[j])) or ctor.group(1) != ctor.group(2):
            continue
        stored = set(re.findall(r"<vtable for (\w+)\+0x10>", "\n".join(lines[j + 1:j + 12])))
        if stored <= {ctor.group(1)}:
            found[ctor.group(1)].add(int(m.group(1), 16))
    return {k: v.pop() for k, v in found.items() if len(v) == 1}


def vtables(elf):
    """X -> [method base names per primary vtable slot], `~` for destructors and None for pure virtuals."""
    addr_names = defaultdict(list)
    tables = {}
    for line in run(TOOL + "nm", "-S", elf).splitlines():
        parts = line.split()
        if len(parts) == 4 and parts[3].startswith("_ZTV"):
            tables[parts[3]] = (int(parts[0], 16), int(parts[1], 16))
    for line in run(TOOL + "nm", "-C", elf).splitlines():
        if m := re.match(r"([0-9a-f]{16}) [TtWw] (.*)", line):
            addr_names[int(m.group(1), 16)].append(m.group(2))
    relocs = {}
    for line in run(TOOL + "readelf", "-rW", elf).splitlines():
        parts = line.split()
        if len(parts) >= 4 and re.fullmatch(r"[0-9a-f]{16}", parts[0]):
            if parts[2] == "R_X86_64_RELATIVE":
                relocs[int(parts[0], 16)] = int(parts[3], 16)
            elif len(parts) >= 5:
                relocs[int(parts[0], 16)] = parts[4]  # a symbol: __cxa_pure_virtual, or _ZTI of a secondary base
    demangled = dict(zip(tables, run(TOOL + "c++filt", *tables).splitlines()))
    out = {}
    for mangled, (start, size) in tables.items():
        name = demangled[mangled].removeprefix("vtable for ")
        slots = []
        for at in range(start + 16, start + size, 8):
            if str(relocs.get(at + 8)).startswith("_ZTI"):
                break  # a secondary vtable's offset-to-top, then its typeinfo
            target = relocs.get(at)
            if not isinstance(target, int):
                slots.append(None)  # __cxa_pure_virtual, or 0 (an abstract class's unrelocated slot)
                continue
            # Every name at the address: identical code folding gives empty virtuals one shared body
            bases = {re.sub(r"\(.*", "", n).split("::")[-1] for n in addr_names.get(target, [])}
            bases = {"~" if b.startswith("~") else b for b in bases}
            slots.append(None if not bases or "__cxa_pure_virtual" in bases else bases)
        out[name] = slots
    return out


def generated(header):
    """X -> (primary base, [own virtual names]) for every class the generated header defines."""
    classes, current = {}, None
    for line in Path(header).read_text().splitlines():
        if m := re.match(r"^struct (\w+)(?: : ([\w:<>, ]+))?$", line):
            current = m.group(1)
            classes[current] = ((m.group(2) or "").split(",")[0].strip() or None, [])
        elif current and (m := re.match(r"^\tvirtual .*?\bvirtual_(\w+)\(", line)):
            classes[current][1].append(m.group(1))
        elif line == "};":
            current = None
    return classes


def slots_of(name, classes):
    base, own = classes.get(name, (None, []))
    return (slots_of(base, classes) if base in classes else []) + own


def normalise(stub):
    if stub in ("Destruct", "DeletingDestruct"):
        return "~"
    return re.sub(r"_\d+$", "", stub)  # the generator numbers overloads: SetTarget_2


def main():
    elf, header, out = sys.argv[1:4]
    classes = generated(header)
    mismatches = []
    for name, slots in sorted(vtables(elf).items()):
        stubs = slots_of(name, classes)
        if name not in classes or not stubs:
            continue
        if len(stubs) != len(slots):
            mismatches.append(f"{name}: {len(stubs)} generated slots, {len(slots)} in the ELF")
            continue
        for i, (stub, slot) in enumerate(zip(stubs, slots)):
            if slot is not None and normalise(stub) not in slot:
                mismatches.append(f"{name} slot {i}: generated virtual_{stub}, ELF {'/'.join(sorted(slot))}")
    for line in mismatches:
        print(line)
    if mismatches:
        sys.exit(1)

    lines = ["// Generated by scripts/elf_layout_facts.py from the Linux v2.7.3.0 game; do not edit.",
             "// sizeof from `operator new` before each constructor call; offsets from the disassembly (phase-4.md).",
             '#include "Baldur_generated.h"', ""]
    lines += [f"static_assert(sizeof({n}) == {s:#x});" for n, s in sorted(sizes(elf).items())
              if n in classes and n not in KNOWN_SIZE_DIFFERENCES]
    lines += [""] + [f"static_assert(__builtin_offsetof({c}, {f}) == {o:#x});" for c, f, o in FIELDS]
    Path(out).write_text("\n".join(lines) + "\n")
    print(f"{len(lines) - 5 - len(FIELDS)} sizeofs, {len(FIELDS)} offsets, 0 vtable mismatches")


if __name__ == "__main__":
    main()
