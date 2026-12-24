#!/usr/bin/env python3
"""
writes src/<Package>/Inc/<Package>Classes.h: the C++ structs and native classes of a script package with their members
in link order, from the output of tools/layout-dump.

    gen_classes.py <layouts.json> <Package>...          packages in dependency order
    gen_classes.py <layouts.json> --check <Package>...  also writes size and offset asserts to stdout

native functions in symbols/natives.csv are declared in their class, and symbols/native_classes.csv gives the arguments of
DECLARE_CLASS. symbols/member_types.csv has the c++ types of members, owner is the script name of the class or struct. symbols/constructed_members.csv has the members a constructor sets, an empty
value clears them. symbols/methods/*.csv have the c++ methods of a class, or of a struct when the name has its F, as they are to be declared. a header src/<Package>/Inc/<Package>Types.h with
hand-written types is included first. src/<Package>/Src/<Package>Classes.cpp gets the IMPLEMENT_CLASS lines. UObject is written by hand in
UnObjBase.h. members with a constructor get NoInit: a class constructor runs on memory that holds the defaults. a vtable pointer member becomes
a base class when symbols/interfaces.txt has the name of the C++ class, and stays a pointer when it has not.
"""
import csv
import glob
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from class_layout import Layouts, ALIGN16

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
BASIC = {"UIntProperty": "INT", "UFloatProperty": "FLOAT", "UByteProperty": "BYTE", "UNameProperty": "FName",
         "UStrProperty": "FString", "UDelegateProperty": "FScriptDelegate", "UInterfaceProperty": "FScriptInterface",
         "UMapProperty": "FScriptMap", "UBoolProperty": "UBOOL"}
FIXED = {"Pointer": "void*", "QWord": "QWORD", "Double": "DOUBLE"}
KEYWORDS = {"class", "struct", "enum", "template", "default", "operator", "new", "delete", "this", "union", "register"}


def write_file(path, text):
    """leaves an unchanged file alone, so nothing is built again for it, and never shows half a file to a build"""
    os.makedirs(os.path.dirname(path), exist_ok=True)
    if os.path.exists(path) and open(path).read() == text:
        return
    with open(path + ".new", "w") as f:
        f.write(text)
    os.replace(path + ".new", path)


class Generator:
    def __init__(self, path, packages):
        self.db = Layouts(path)
        self.packages = packages
        self.natives = {}
        with open(os.path.join(ROOT, "symbols", "natives.csv")) as f:
            for row in csv.DictReader(f):
                self.natives.setdefault(row["class"], []).append(row["name"])
        self.virtuals = {}
        for path in sorted(glob.glob(os.path.join(ROOT, "symbols", "methods", "*.csv"))):
            with open(path) as f:
                for row in csv.DictReader(f):
                    known = self.virtuals.setdefault(row["class"], [])
                    code = lambda d: d.split("//")[0].split("{")[0].strip().rstrip(";")
                    if not any(code(row["declaration"]) == code(d) for d in known):
                        known.append(row["declaration"])
        # what a constructor writes over the copied defaults
        with open(os.path.join(ROOT, "symbols", "constructed_members.csv")) as f:
            self.constructed = {(r["owner"], r["member"]): r["value"] for r in csv.DictReader(f)}
        self.args = {}
        with open(os.path.join(ROOT, "symbols", "native_classes.csv")) as f:
            for row in csv.DictReader(f):
                self.args[row["name"]] = row
        # the c++ types of members that script only knows as a mirror, a pointer or an array of numbers
        self.cpp = {}
        with open(os.path.join(ROOT, "symbols", "member_types.csv")) as f:
            for row in csv.DictReader(f):
                self.cpp[row["owner"], row["member"]] = row["type"]
        with open(os.path.join(ROOT, "symbols", "interfaces.txt")) as f:
            self.interfaces = {line.split()[0] for line in f if line.strip() and line[0] != "#"}
        self.structs, self.classes = [], {}
        self.kept = {}
        names = {}
        for (kind, name), found in self.db.items.items():
            for s in found:
                if s["package"] not in packages:
                    continue
                for p in s["properties"]:
                    if (name, p["name"]) in self.cpp:
                        p["cpp"] = self.cpp[name, p["name"]]
                if kind == "class":
                    self.classes[name] = s
                elif name not in FIXED:
                    self.structs.append(s)
                    names.setdefault(name, []).append(s)
        # a struct name used in two classes gets the owner's name in front
        self.names = {}
        for name, found in names.items():
            for s in found:
                self.names[id(s)] = "F" + (s["outer"] if len(found) > 1 else "") + name

    def is_base(self, p):
        return p["name"].startswith("VfTable_") and p["name"][8:] in self.interfaces

    def is_vtable(self, s, p):
        """the vtable member of a struct whose virtual methods are known"""
        return p["name"] == "VfTable" and s["kind"] == "struct" and any("virtual " in d for d in self.virtuals.get(self.names[id(s)], []))

    def bases(self, s):
        """the C++ bases after the first. their vtables come right after the members of the super class."""
        found = [self.is_base(p) for p in s["properties"]]
        assert found == sorted(found, reverse=True), s["name"]
        return [p["name"][8:] for p in s["properties"] if self.is_base(p)]

    def is_actor(self, s):
        while s:
            if s["name"] == "Actor":
                return True
            s = self.db.find("class", s["super"]) if s["super"] else None
        return False

    def class_name(self, name):
        s = self.db.find("class", name) if name else None
        return "UObject" if s is None else ("A" if self.is_actor(s) else "U") + name

    def native(self, name):
        """the nearest native class: a script class has no C++ type"""
        s = self.db.find("class", name) if name else None
        while s and not (s["classFlags"] & 0x80 and s["package"] in self.packages):
            s = self.db.find("class", s["super"]) if s["super"] else None
        return s["name"] if s else None

    def type(self, p, used):
        if "cpp" in p:
            return p["cpp"]
        t = p["type"]
        if t in BASIC:
            return BASIC[t]
        if t == "UStructProperty":
            if p["structName"] in FIXED:
                return FIXED[p["structName"]]
            s = self.db.find("struct", p["structName"], p["structOuter"])
            used.append(s)
            return self.names[id(s)]
        if t == "UArrayProperty":
            inner = p["inner"]
            return f"TArray<{self.type(inner, used)}>" if inner else "TArray<BYTE>"
        if t == "UClassProperty":
            return "class UClass*"
        # Core's own C++ classes have no script class
        if p["objectClass"] and self.db.find("class", p["objectClass"]) is None:
            return f"class U{p['objectClass']}*"
        return f"class {self.class_name(self.native(p['objectClass']))}*"

    def keeps(self, t):
        """a member type whose constructor clears it unless it is given NoInit"""
        if t.startswith(("TArray<", "TIndirectArray<", "TMap<", "TRefCountPtr<")) or t.endswith("BulkData") or t in ("FString", "FName", "FScriptDelegate", "FScriptMap"):
            return True
        s = next((x for x in self.structs if self.names[id(x)] == t), None)
        return bool(s) and self.struct_keeps(s)

    def struct_keeps(self, s):
        if id(s) not in self.kept:
            self.kept[id(s)] = False
            sup = self.db.find("struct", s["super"], s["superOuter"]) if s["super"] else None
            self.kept[id(s)] = any("(ENoInit)" in d for d in self.virtuals.get(self.names[id(s)], [])) or bool(sup and self.struct_keeps(sup)) or any(self.keeps(self.type(p, [])) for p in s["properties"])
        return self.kept[id(s)]

    def no_init_constructor(self, s):
        """the constructors of a struct with members that keep their memory"""
        name = self.names[id(s)]
        sup = self.db.find("struct", s["super"], s["superOuter"]) if s["super"] else None
        init = [f"{self.names[id(sup)]}(NoInit)"] if sup and self.struct_keeps(sup) else []
        for p in s["properties"]:
            if self.keeps(self.type(p, [])):
                m = p["name"] + ("_" if p["name"] in KEYWORDS else "")
                init.append(f"{m}{{{', '.join(['NoInit'] * p['arrayDim'])}}}" if p["arrayDim"] > 1 else f"{m}(NoInit)")
        return ["", f"    {name}() = default;", f"    {name}(ENoInit) : " + ", ".join(init) + " {}"]

    def members(self, s):
        out, used, before = [], [], ""
        for p in s["properties"]:
            if s["name"] == "Object" and p["name"] == "VfTableObject" or self.is_base(p) or self.is_vtable(s, p):
                continue
            name = p["name"] + ("_" if p["name"] in KEYWORDS else "")
            # the console's compiler never lets flags and bytes share a word, the one of the host does
            kind = {"UBoolProperty": "flag" if p["arrayDim"] == 1 else "", "UByteProperty": "byte"}.get(p["type"], "")
            if {before, kind} == {"flag", "byte"}:
                out.append("    BITFIELD : 0;")
            before = kind
            if p["type"] == "UBoolProperty" and p["arrayDim"] == 1:
                out.append(f"    BITFIELD {name} : 1;")
            else:
                dim = f"[{p['arrayDim']}]" if p["arrayDim"] > 1 else ""
                t = self.type(p, used)
                init = "{" + ", ".join(["NoInit"] * p["arrayDim"]) + "}" if s["kind"] == "class" and self.keeps(t) else ""
                if (s["name"], p["name"]) in self.constructed:
                    init = "{" + self.constructed[s["name"], p["name"]] + "}"
                out.append(f"    {t} {name}{dim}{init};")
        return out, used

    def ordered(self):
        """structs and native classes, bases and members by value first"""
        done, out = set(), []

        def visit(s, trail=()):
            if id(s) in done or id(s) in trail:
                return
            trail = trail + (id(s),)
            if s["super"]:
                visit(self.db.find(s["kind"], s["super"], s["superOuter"]), trail)
            for m in self.members(s)[1]:
                visit(m, trail)
            done.add(id(s))
            out.append(s)

        for s in self.structs:
            if self.native(s["outer"]) == s["outer"] or s["package"] == "Core":
                visit(s)
        for s in self.classes.values():
            if s["classFlags"] & 0x80:
                visit(s)
        return out

    def declare(self, s, name):
        a = self.args[s["name"]]
        within = self.args[a["within"]]["name"]
        out = [f'    DECLARE_CLASS({name}, {self.class_name(s["super"])}, {self.class_name(within)}, 0x{a["flags"]}, "{a["package"]}", "{a["config"]}")', ""]
        if a["own_static_constructor"] == "1":
            out.append(f'    void StaticConstructor(); // {a["static_constructor"]}')
        if a["own_initialize_values"] == "1":
            out.append(f'    void InitializeIntrinsicPropertyValues(); // {a["initialize_values"]}')
        if any(b.startswith("IUI") for b in self.bases(s)):
            out.append("    UObject* GetUObjectInterface() override { return this; }")
        out += [f"    {line}" for line in self.virtuals.get(s["name"], [])]
        return out

    def text(self, s):
        rows, _ = self.members(s)
        if s["kind"] == "class":
            name = self.class_name(s["name"])
            base = f" : public {self.class_name(s['super'])}" if s["super"] else ""
            base += "".join(f", public {b}" for b in self.bases(s))
            head = [f"class {name}{base}", "{", "public:"]
            head[-1:] = self.declare(s, name)
            if self.bases(s):
                # the members come after the other bases, which end at a pointer
                head.insert(0, f"template <> inline constexpr size_t SuperAlignment<{self.class_name(s['super'])}, {name}> = alignof(void*);")
            if name in self.natives:
                rows = rows + [""] + [f"    void {n}(FFrame& Stack, RESULT_DECL);" for n in self.natives[name]]
        else:
            name = self.names[id(s)]
            sup = self.db.find("struct", s["super"], s["superOuter"]) if s["super"] else None
            align = "alignas(16) " if s["name"] in ALIGN16 else "alignas(4) " if s["name"] == "Color" else ""
            if name in self.virtuals:
                rows = rows + [""] + [f"    {line}" for line in self.virtuals[name]]
            if self.struct_keeps(s) and not any(line.startswith(f"{name}(") and "(ENoInit)" in line for line in self.virtuals.get(name, [])):
                rows = rows + self.no_init_constructor(s)
            head = [f"struct {align}{name}" + (f" : {self.names[id(sup)]}" if sup else ""), "{"]
            # no member may go into the unused bytes at the end of the super. a super of plain numbers has none.
            if sup and self.names[id(sup)] not in ("FVector", "FGuid"):
                head.append(f"    alignas({self.names[id(sup)]}) BYTE AfterSuper[0];")
        return "\n".join(head + rows + ["};", ""]), name

    def write(self, check):
        order = self.ordered()
        for package in self.packages:
            mine = [s for s in order if s["package"] == package and not (s["kind"] == "class" and s["name"] == "Object")]
            before = self.packages[:self.packages.index(package)]
            out = [f"// script structs and native classes of {package}. written by tools/gen_classes.py, do not edit.",
                   "#pragma once", ""]
            out += [f'#include "{p}Classes.h"' for p in before[-1:]] or ['#include "UnObjBase.h"']
            if os.path.exists(os.path.join(ROOT, "src", package, "Inc", f"{package}Types.h")):
                out.append(f'#include "{package}Types.h"')
            body = "\n".join(self.text(s)[0] for s in mine)
            own = {self.text(s)[1] for s in mine if s["kind"] == "class"}
            fwd = sorted(set(re.findall(r"\bclass (\w+)\*", body)) | own)
            out += [""] + [f"class {n};" for n in fwd] + ["", body]
            path = os.path.join(ROOT, "src", package, "Inc", f"{package}Classes.h")
            write_file(path, "\n".join(out))
            path = os.path.join(ROOT, "src", package, "Src", f"{package}Classes.cpp")
            text = f'// the class objects of {package}. written by tools/gen_classes.py, do not edit.\n#include "{package}Classes.h"\n#include "UnClass.h"\n\n'
            write_file(path, text + "".join(f"IMPLEMENT_CLASS({self.text(s)[1]})\n" for s in mine if s["kind"] == "class"))
            print(f"{package}: {len(own)} classes, {len(mine) - len(own)} structs", file=sys.stderr)
        if check:
            for s in order:
                if s["kind"] == "class" and s["name"] == "Object":
                    continue
                size, _, _, rows = self.db.layout(s)
                name = self.text(s)[1]
                print(f'static_assert(sizeof({name}) == {size:#x}, "{name}");')
                for off, mask, p in rows:
                    if not mask and p["name"] != "VfTableObject" and not self.is_base(p) and not self.is_vtable(s, p):
                        m = p["name"] + ("_" if p["name"] in KEYWORDS else "")
                        print(f'static_assert(__builtin_offsetof({name}, {m}) == {off:#x}, "{name}::{m}");')


def main():
    args = sys.argv[1:]
    check = "--check" in args
    args = [a for a in args if a != "--check"]
    if len(args) < 2:
        sys.exit(__doc__)
    Generator(args[0], args[1:]).write(check)


if __name__ == "__main__":
    main()
