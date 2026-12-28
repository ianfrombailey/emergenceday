"""the path nodes of the campaign's levels, read from their packages.
bake_cover.py <CookedXenon folder> lists <out folder>: a nodes-<level>.txt each ("x y z" a line), the places a bake tour goes to
bake_cover.py <CookedXenon folder> <folder of geo-*.bin>...: how much of each level a tour saw, by package. a package whose nodes
are missing is a part of the level where nothing is baked"""
import collections
import glob
import multiprocessing
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from tour_list import Reader, summary, unpack

NODES = re.compile(r"(PathNode|CoverNode|CoverSlotMarker|CoverLink|PlayerStart|DoorMarker|LiftCenter|LiftExit|JumpPoint|Ladder|WarCheckpoint|Teleporter|Objective|PickupFactory)$")


def key(place):
    return tuple(int(v // 16) for v in place)


def nodes(path):
    data = open(path, "rb").read()
    try:
        s = summary(data)
    except struct.error: # (an empty package)
        return path, [], []
    data = unpack(data, s, False) if s["chunks"] else data
    r = Reader(data, s["name_at"])
    names = []
    for _ in range(s["names"]):
        names.append(r.text())
        r.at += 8
    if "Location" not in names:
        return path, [], names
    tag = struct.pack(">ii", names.index("Location"), 0)
    r.at = s["import_at"]
    imports = []
    for _ in range(s["imports"]):
        r.at += 20
        imports.append(names[r.int()])
        r.int()
    r.at = s["export_at"]
    found = []
    for _ in range(s["exports"]):
        kind = r.int()
        r.at += 20
        r.at += 8
        size = r.int()
        at = r.int() if size else 0
        r.skip(12 * r.int() + 4)
        if s["version"] >= 0x142:
            r.skip(4 * r.int() + 16)
        if kind < 0 and NODES.search(imports[-kind - 1]):
            # (the actor's own place comes after those in the class's structs)
            place = data.rfind(tag, at, at + size)
            if place >= 0:
                found.append(struct.unpack_from(">3f", data, place + 32))
    return path, found, names


def level_nodes(folder):
    """the nodes of each level by package. a level is a persistent package and all those it names"""
    paths = [p for p in sorted(glob.glob(os.path.join(folder, "SP_*.xxx"))) if "_LOC_" not in p]
    every, named = {}, {}
    with multiprocessing.Pool(4) as pool:
        for path, found, names in pool.imap(nodes, paths, 4):
            package = os.path.basename(path)[:-4]
            every[package.lower()] = (package, found)
            if package.endswith("_P"):
                named[package] = {n.lower() for n in names} | {package.lower()}
    # (a name's number at its end is not in the table of names)
    bare = {n: re.sub(r"_(0|[1-9]\d*)$", "", n) for n in every}
    return {level: {every[n][0]: every[n][1] for n in sorted(every) if every[n][1] and (n in names or bare[n] in names)} for level, names in named.items()}


def toured(folder):
    have = collections.defaultdict(set)
    for path in glob.glob(os.path.join(folder, "geo-*.bin")):
        with open(path, "rb") as f:
            end = os.path.getsize(path)
            f.seek(16)
            while f.tell() + 8 <= end:
                kind, size = struct.unpack("<2I", f.read(8))
                if kind != 3:
                    f.seek(size, 1)
                    continue
                body = f.read(size)
                if len(body) < size: # (the tour was cut off here)
                    break
                for i in range(struct.unpack_from("<I", body)[0]):
                    have[os.path.basename(path)[4:12]].add(key(struct.unpack_from("<3f", body, 12 + 24 * i)))
    return have


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    levels = level_nodes(sys.argv[1])
    if sys.argv[2] == "lists":
        for level, packages in sorted(levels.items()):
            places = {key(p): p for found in packages.values() for p in found}
            with open(os.path.join(sys.argv[3], f"nodes-{level.lower()}.txt"), "w") as f:
                f.writelines("%.9g %.9g %.9g\n" % p for p in places.values())
            print(f"{level}: {len(places)} nodes in {len(packages)} packages")
        return
    have = collections.defaultdict(set)
    for folder in sys.argv[2:]:
        for m, keys in toured(folder).items():
            have[m] |= keys
    for level, packages in sorted(levels.items()):
        every = {key(p) for found in packages.values() for p in found}
        best = max(have, key=lambda m: len(have[m] & every))
        print(f"{level}: {len(every)} nodes, {len(have[best] & every)} toured ({best})")
        for package, found in sorted(packages.items()):
            missing = [p for p in found if key(p) not in have[best]]
            if missing:
                print(f"    {package}: {len(missing)} of {len(found)} missing, the first at {missing[0][0]:.0f} {missing[0][1]:.0f} {missing[0][2]:.0f}")


if __name__ == "__main__":
    main()
