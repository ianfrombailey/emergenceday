#!/usr/bin/env python3
"""
writes src/<Package>/Src/<Package>Registrants.cpp: the native functions of a package with their tokens and names, and the
function that registers them and the classes. natives without a body in the sources get one in <Package>NativeStubs.cpp.
run it again after writing a native by hand.

    gen_registrants.py <layouts.json> <Package>...

symbols/registered_classes.csv has the classes the original registers, in its order. those without a c++ class yet are listed and
left out. a package without rows there gets the classes of its script.
symbols/native_names.csv has the names from the binary's tables, symbols/native_poll.csv natives without a name there. a native the script does not have gets token -1.
"""
import csv
import glob
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gen_classes import Generator, ROOT, write_file


def expand_macros(text, shared):
    """the text with the uses of macros that define natives replaced by their bodies."""
    macros = {}
    for source in (shared, text):
        for m in re.finditer(r"^#define (\w+)\(([^)]*)\)((?:[^\n]*\\\n)*[^\n]*)", source, re.M):
            macros[m[1]] = ([a.strip() for a in m[2].split(",")], m[3].replace("\\\n", "\n"))
    macros = {n: b for n, b in macros.items() if "::exec" in b[1] or "::native" in b[1] or "NATIVES(" in b[1] or "SUBSCRIBER_" in b[1]}
    body = re.sub(r"^#define (?:[^\n]*\\\n)*[^\n]*", "", text, flags=re.M)
    for _ in range(4):
        def use(m):
            names, lines = macros[m[1]]
            for name, value in zip(names, m[2].split(",")):
                lines = re.sub(rf"\b{name}\b", lambda _: value.strip(), lines)
            return "\n" + lines
        if macros:
            body = re.sub(rf"\b({'|'.join(macros)})\(([^()]*)\)", use, body)
    return body


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    dump = json.load(open(sys.argv[1]))
    gen = Generator(sys.argv[1], [p["name"] for p in dump])
    tokens = {f"{gen.class_name(n['ownerClass'])}exec{n['name']}": n["native"] for p in dump for n in p["natives"]}
    package_of = {gen.class_name(s["name"]): s["package"] for s in gen.classes.values()}
    names = {}
    for row in csv.DictReader(open(os.path.join(ROOT, "symbols", "native_names.csv"))):
        owner, function = re.match(r"(\w+?)exec([A-Z]\w*)$", row["name"]).groups()
        names.setdefault(package_of.get(owner), []).append((owner, function, row["handler"]))
    # what a latent native runs each tick until it is done. no script names these.
    for row in csv.DictReader(open(os.path.join(ROOT, "symbols", "native_poll.csv"))):
        tokens[row["class"] + row["name"]] = int(row["token"])
        names.setdefault(package_of.get(row["class"]), []).append((row["class"], row["name"][4:], row["address"]))
    if None in names:
        print("no package:", names[None])
    written = set()
    headers = [open(h).read() for h in glob.glob(os.path.join(ROOT, "src", "*", "Inc", "*.h"))]
    shared = "\n".join(h for h in headers if re.search(r"^#define .*NATIVES?\(", h, re.M))
    for path in glob.glob(os.path.join(ROOT, "src", "*", "Src", "*.cpp")):
        if not path.endswith("NativeStubs.cpp"):
            written.update(re.findall(r"^ *void (\w+::exec\w+)\(", expand_macros(open(path).read(), shared), re.M))
    extra = json.load(open(os.path.join(ROOT, "symbols", "native_macros.json"))) if os.path.exists(
        os.path.join(ROOT, "symbols", "native_macros.json")) else []
    written.update(extra)
    declared = {}
    for path in glob.glob(os.path.join(ROOT, "src", "*", "Inc", "*.h")):
        for name in re.findall(r"^    DECLARE_CLASS\((\w+),", open(path).read(), re.M):
            declared[name] = os.path.basename(path)
    registered = {}
    for row in csv.DictReader(open(os.path.join(ROOT, "symbols", "registered_classes.csv"))):
        registered.setdefault(row["package"], []).append(row["class"])
    for package in sys.argv[2:]:
        rows = names.get(package, [])
        source = os.path.join(ROOT, "src", package, "Src")
        classes = []
        listed = os.path.join(source, f"{package}Classes.cpp")
        if os.path.exists(listed):
            classes = re.findall(r"^IMPLEMENT_CLASS\((\w+)\)", open(listed).read(), re.M)
        missing = [c for c in registered.get(package, []) if c not in declared]
        if package in registered:
            classes = [c for c in registered[package] if c in declared]
        include = '#include "UnClass.h"\n' if package == "Core" else f'#include "{package}Classes.h"\n#include "UnClass.h"\n'
        out = [f"// the natives and classes of {package}. written by tools/gen_registrants.py, do not edit.", include]
        extra_headers = {declared[c] for c in classes if package in registered} - {"UnClass.h", "UnObjBase.h", f"{package}Classes.h"}
        out[-1] = "".join(f'#include "{h}"\n' for h in sorted(set(re.findall(r'"(.*?)"', include)) | extra_headers))
        out.append(f"static const FNativeFunction {package}Natives[] = {{")
        for owner, function, _ in rows:
            token = tokens.get(owner + "exec" + function, 0) or -1
            name = "" if function.startswith("Poll") else f"int{owner}exec{function}"
            out.append(f'    {{ "{name}", {token}, static_cast<Native>(&{owner}::exec{function}) }},')
        out += ["    {}, // the end", "};", "", f"static const void* Find{package}Native(const char* name) {{ return FindNative({package}Natives, name); }}",
                "", f"void AutoInitializeRegistrants{package}(INT& lookup)", "{", f"    RegisterNatives({package}Natives);",
                f"    GNativeLookups[lookup++] = Find{package}Native;"]
        out += [f"    {c}::StaticClass();" for c in classes] + ["}", ""]
        write_file(os.path.join(source, f"{package}Registrants.cpp"), "\n".join(out))
        stubs = [r for r in rows if f"{r[0]}::exec{r[1]}" not in written]
        out = [f"// natives of {package} that are not written yet. written by tools/gen_registrants.py, do not edit.", include]
        out += [f"void {o}::exec{f}(FFrame& Stack, RESULT_DECL) {{ NOT_DECOMPILED(0x{h}); }}" for o, f, h in stubs] + [""]
        write_file(os.path.join(source, f"{package}NativeStubs.cpp"), "\n".join(out))
        print(f"{package}: {len(rows)} natives, {len(stubs)} not written, {len(classes)} classes" + (f", no class yet: {' '.join(missing)}" if missing else ""))


if __name__ == "__main__":
    main()
