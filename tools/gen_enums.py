#!/usr/bin/env python3
"""
writes src/<Package>/Inc/<Package>Enums.h with the script enums of native classes, from the output of
tools/layout-dump.

    gen_enums.py <layouts.json> <Package>...

names used by more than one enum of the same or an earlier package on the command line are reported and the later
enum gets its own namespace.
"""
import json
import os
import sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    dump = {p["name"]: p for p in json.load(open(sys.argv[1]))}
    used = {}
    for name in sys.argv[2:]:
        package = dump[name]
        native = {s["name"] for s in package["structs"] if s["kind"] == "class" and s["classFlags"] & 0x80}
        out = [f"// script enums of {name}'s native classes. written by tools/gen_enums.py, do not edit.", "#pragma once", ""]
        count = 0
        for e in sorted(package["enums"], key=lambda e: (e["outer"], e["name"])):
            if e["outer"] not in native:
                continue
            clash = [n for n in e["names"] + [e["name"]] if n in used]
            if clash:
                print(f"{name}.{e['outer']}.{e['name']}: {clash[0]} is also in {used[clash[0]]}")
                out += [f"namespace {e['outer']}Enums", "{"]
            else:
                used.update({n: f"{name}.{e['outer']}.{e['name']}" for n in e["names"] + [e["name"]]})
            out += [f"// {e['outer']}", f"enum {e['name']}", "{"]
            out += [f"    {n} = {i}," for i, n in enumerate(e["names"])] + ["};"]
            if clash:
                out.append("}")
            out.append("")
            count += 1
        path = os.path.join(ROOT, "src", name, "Inc", f"{name}Enums.h")
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w") as f:
            f.write("\n".join(out))
        print(f"{name}: {count} enums")


if __name__ == "__main__":
    main()
