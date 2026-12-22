#!/usr/bin/env python3
"""
writes one shell per script native: the parameter reads that follow from its script signature, then NOT_DECOMPILED with
the address of the body. the shells are a start for hand-written code and do not count as decompiled.

    gen_natives.py <layouts.json> <natives.tsv> <out dir>

natives.tsv is the output of tools/ghidra/UnrealNatives.java: entry, function, Class::execName. natives of the script
without an entry, and entries without a script native, are listed in <out dir>/unmatched.txt.
"""
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gen_classes import Generator

OPTIONAL, OUT, RETURN = 0x10, 0x100, 0x400
SIMPLE = {"UIntProperty": "INT", "UByteProperty": "BYTE", "UFloatProperty": "FLOAT", "UNameProperty": "NAME",
          "UStrProperty": "STR", "UBoolProperty": "UBOOL"}


def read(gen, p):
    out = "_REF" if p["flags"] & OUT else ""
    note = " // optional, default not read yet" if p["flags"] & OPTIONAL else ""
    if p["type"] in SIMPLE:
        return f"    P_GET_{SIMPLE[p['type']]}{out}({p['name']});{note}"
    t = gen.type(p, [])
    if t.startswith("class ") and t.endswith("*"):
        return f"    P_GET_OBJECT{out}({t[6:-1]}, {p['name']});{note}"
    return f"    P_GET_STRUCT{out}({t}, {p['name']});{note}"


def main():
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    packages = [p["name"] for p in json.load(open(sys.argv[1]))]
    dump = json.load(open(sys.argv[1]))
    gen = Generator(sys.argv[1], packages)
    entries = {}
    for line in open(sys.argv[2]):
        parts = line.split()
        if len(parts) == 3:
            entries[parts[2]] = parts[1]
    os.makedirs(sys.argv[3], exist_ok=True)
    seen, missing, total = set(), [], 0
    for package in dump:
        shells = []
        for n in sorted(package["natives"], key=lambda n: (n["ownerClass"], n["name"])):
            key = f"{gen.class_name(n['ownerClass'])}::exec{n['name']}"
            if key not in entries:
                missing.append(f"script only  {package['name']} {key}")
                continue
            if key in seen:
                continue
            seen.add(key)
            result = [p for p in n["parms"] if p["flags"] & RETURN]
            returns = gen.type(result[0], []) if result else "void"
            rows = [read(gen, p) for p in n["parms"] if not p["flags"] & RETURN]
            shells.append("\n".join([f"// {entries[key]}: returns {returns}", f"void {key}(FFrame& Stack, RESULT_DECL)", "{"]
                                    + rows + ["    P_FINISH;", f"    NOT_DECOMPILED(0x{entries[key]});", "}", ""]))
        if shells:
            with open(os.path.join(sys.argv[3], package["name"] + "Natives.cpp"), "w") as f:
                f.write("\n".join(shells))
        total += len(shells)
    missing += [f"binary only  {entries[k]} {k}" for k in sorted(entries) if k not in seen]
    with open(os.path.join(sys.argv[3], "unmatched.txt"), "w") as f:
        f.write("\n".join(missing) + "\n")
    print(f"{total} shells, {len(missing)} unmatched")


if __name__ == "__main__":
    main()
