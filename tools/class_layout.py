#!/usr/bin/env python3
"""
computes the console layout of every script class and struct from the output of tools/layout-dump.

    class_layout.py <layouts.json> sizes               all classes: size, own start, package, super
    class_layout.py <layouts.json> show <Name> [all]   members with offsets; "all" includes the parents
    class_layout.py <layouts.json> at <Class> <hex>    the member at an offset

the sizes of all 1,160 script classes registered in default.xex match (symbols/classes.csv).
"""
import json
import sys

# size, alignment
BASIC = {
    "UIntProperty": (4, 4), "UFloatProperty": (4, 4), "UByteProperty": (1, 1), "UObjectProperty": (4, 4),
    "UComponentProperty": (4, 4), "UClassProperty": (4, 4), "UNameProperty": (8, 4), "UStrProperty": (12, 4),
    "UArrayProperty": (12, 4), "UDelegateProperty": (12, 4), "UInterfaceProperty": (8, 4),
    "UMapProperty": (20, 4),
}
STRUCTS = {"Pointer": (4, 4), "QWord": (8, 4), "Double": (8, 4)}
ALIGN16 = {"Matrix"}


class Layouts:
    def __init__(self, path):
        self.items = {}
        for package in json.load(open(path)):
            for s in package["structs"]:
                s["package"] = package["name"]
                self.items.setdefault((s["kind"], s["name"]), []).append(s)
        self.done = {}

    def find(self, kind, name, outer=None):
        found = self.items.get((kind, name), [])
        return next((s for s in found if s["outer"] == outer), found[0] if found else None)

    def element(self, p):
        if p["type"] != "UStructProperty":
            return BASIC[p["type"]]
        if p["structName"] in STRUCTS:
            return STRUCTS[p["structName"]]
        s = self.find("struct", p["structName"], p["structOuter"])
        if s is None:
            raise KeyError(f"struct {p['structName']} of {p['name']}")
        size, align, _, _ = self.layout(s)
        return size, align

    def layout(self, s):
        """size, alignment, start of the own members, [(offset, bool mask, property)]"""
        key = id(s)
        if key in self.done:
            return self.done[key]
        pos, align = 0, 4 if s["kind"] == "class" else 1
        if s["super"]:
            parent = self.find(s["kind"], s["super"], s["superOuter"])
            if parent is None:
                raise KeyError(f"parent {s['super']} of {s['name']}")
            pos, align, _, _ = self.layout(parent)
        if s["name"] in ALIGN16 and s["kind"] == "struct":
            align = 16
        start, rows, word, bit = pos, [], None, 0
        for p in s["properties"]:
            if p["type"] == "UBoolProperty" and p["arrayDim"] == 1:
                if word is None or bit == 32:
                    word, bit = (pos + 3) & ~3, 0
                    pos = word + 4
                    align = max(align, 4)
                rows.append((word, 1 << bit, p))
                bit += 1
                continue
            word = None
            size, a = (4, 4) if p["type"] == "UBoolProperty" else self.element(p)
            pos = (pos + a - 1) & -a
            rows.append((pos, 0, p))
            pos += size * p["arrayDim"]
            align = max(align, a)
        self.done[key] = ((pos + align - 1) & -align, align, start, rows)
        return self.done[key]


def describe(p):
    t = p["type"][1:].replace("Property", "")
    t = p["structName"] or p["objectClass"] or p["enum"] or t
    if p["inner"]:
        t = f"Array<{describe(p['inner'])}>"
    return t + (f"[{p['arrayDim']}]" if p["arrayDim"] > 1 else "")


def print_rows(rows):
    for off, mask, p in rows:
        print(f"  {off:04x} {mask:08x} {p['name']} : {describe(p)}" if mask else f"  {off:04x}          {p['name']} : {describe(p)}")


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    db, cmd, args = Layouts(sys.argv[1]), sys.argv[2], sys.argv[3:]
    if cmd == "sizes":
        for (kind, name), found in sorted(db.items.items()):
            for s in found:
                if kind == "class":
                    size, _, start, _ = db.layout(s)
                    native = "native" if s["classFlags"] & 0x80 else "script"
                    print(f"{size:05x} {start:05x} {native} {s['package']}.{name} {s['super'] or '-'}")
    elif cmd in ("show", "at") and args:
        s = db.find("class", args[0]) or db.find("struct", args[0])
        if s is None:
            sys.exit(f"no class or struct {args[0]}")
        chain = [s]
        while (cmd == "at" or "all" in args[1:]) and chain[0]["super"]:
            chain.insert(0, db.find(s["kind"], chain[0]["super"], chain[0]["superOuter"]))
        for c in chain:
            size, align, start, rows = db.layout(c)
            if cmd == "at":
                want = int(args[1], 16)
                rows = [r for r in rows if r[0] == max([q[0] for q in rows if q[0] <= want], default=-1)]
                if not start <= want < size or not rows:
                    continue
            print(f"{c['kind']} {c['name']} : {c['super'] or '-'}  start {start:x} size {size:x} align {align}")
            print_rows(rows)
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()
