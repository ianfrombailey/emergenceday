"""the path nodes of the campaign's levels, read from their packages.
bake_cover.py <CookedXenon folder> lists <out folder>: a nodes-<level>.txt each ("x y z" a line), the places a bake tour goes to
bake_cover.py <CookedXenon folder> <folder of geo-*.bin>...: how much of each level a tour saw, by package. a package whose nodes
are missing is a part of the level where nothing is baked
bake_cover.py <CookedXenon folder> pieces <folder of geo-*.bin> [map id]...: the streamed levels of each map that hold static
meshes, held against what its tour wrote. by the names in the export when the tour wrote them, else by place: how many of a
package's static mesh actors stand inside an exported mesh's box (under nine tenths: not exported). ends with 1 when a piece
of a named map was never exported. packages with under ten such actors are listed and not counted
(ALLOW=name,name: pieces that may be missing, as a cutscene's level that no volume loads; VERBOSE=1: every package's count)"""
import collections
import glob
import multiprocessing
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from tour_list import Reader, summary, unpack

PIECES = re.compile(r"StaticMeshActor$")
NODES = re.compile(r"(PathNode|CoverNode|CoverSlotMarker|CoverLink|PlayerStart|DoorMarker|LiftCenter|LiftExit|JumpPoint|Ladder|WarCheckpoint|Teleporter|Objective|PickupFactory)$")


def key(place):
    return tuple(int(v // 16) for v in place)


def nodes(path):
    return places(path, NODES)


def actors(path):
    return places(path, PIECES)


def places(path, classes):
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
        if kind < 0 and classes.search(imports[-kind - 1]):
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


def packages_of(folder, read):
    """what read finds in each level's packages, by level and package"""
    paths = [p for p in sorted(glob.glob(os.path.join(folder, "SP_*.xxx"))) if "_LOC_" not in p]
    every, named = {}, {}
    with multiprocessing.Pool(4) as pool:
        for path, found, names in pool.imap(read, paths, 4):
            package = os.path.basename(path)[:-4]
            every[package.lower()] = (package, found)
            if package.endswith("_P"):
                named[package] = {n.lower() for n in names} | {package.lower()}
    bare = {n: re.sub(r"_(0|[1-9]\d*)$", "", n) for n in every}
    return {level: {every[n][0]: every[n][1] for n in sorted(every) if every[n][1] and (n in names or bare[n] in names)} for level, names in named.items()}


def map_id(level):
    """as GetBakedMapId: the persistent level's name, lower case"""
    sum = 2166136261
    for c in level.lower().encode():
        sum = ((sum ^ (c | 0x20)) * 16777619) & 0xFFFFFFFF
    return "%08x" % (sum or 1)


def exported(folder, wanted):
    """by map: the level names its tour wrote, and the boxes of its meshes"""
    names, boxes = collections.defaultdict(set), collections.defaultdict(list)
    for path in sorted(glob.glob(os.path.join(folder, "geo-*.bin"))):
        m = os.path.basename(path)[4:12]
        if wanted and m not in wanted:
            continue
        data = open(path, "rb").read()
        at = 16
        while at + 8 <= len(data):
            kind, size = struct.unpack_from("<2I", data, at)
            at += 8
            if at + size > len(data): # (the tour was cut off here)
                break
            if kind == 1:
                boxes[m].append(struct.unpack_from("<6f", data, at + 28))
            elif kind == 4:
                length = struct.unpack_from("<I", data, at)[0]
                names[m].add(data[at + 4:at + 4 + length].decode("latin1"))
            at += size
    return names, boxes


def pieces(cooked, folder, wanted):
    allowed = {n.lower() for n in os.environ.get("ALLOW", "").split(",") if n}
    names, boxes = exported(folder, wanted)
    step, edge, small, bad = 500.0, 50.0, 10, 0
    for level, packages in sorted(packages_of(cooked, actors).items()):
        m = map_id(level)
        if (wanted and m not in wanted) or (m not in boxes and not wanted):
            continue
        if m not in boxes:
            print(f"{level} ({m}): NO EXPORT")
            bad += 1
            continue
        grid = collections.defaultdict(list)
        for box in boxes[m]:
            o, e = box[:3], box[3:]
            if max(e) > 20000:
                continue
            for x in range(int((o[0] - e[0] - edge) // step), int((o[0] + e[0] + edge) // step) + 1):
                for y in range(int((o[1] - e[1] - edge) // step), int((o[1] + e[1] + edge) // step) + 1):
                    grid[x, y].append(box)
        lacking, partly = [], []
        for package, found in sorted(packages.items()):
            inside = sum(1 for p in found if any(all(abs(p[a] - b[a]) <= b[a + 3] + edge for a in range(3)) for b in grid.get((int(p[0] // step), int(p[1] // step)), ())))
            # (a piece that is whole in an export has nearly all its actors inside meshes: 97 in 100 and more)
            if names[m]:
                missing = package.lower() not in names[m] or inside * 2 < len(found)
                if not missing and inside * 10 < len(found) * 9:
                    partly.append(f"{package} ({inside} of {len(found)})")
            else:
                missing = inside * 10 < len(found) * 9
            if os.environ.get("VERBOSE"):
                print(f"    {package}: {inside} of {len(found)}")
            if missing:
                # (a handful of meshes in a script's level says little, and nothing of the triangles drawn)
                excused = ", allowed" if package.lower() in allowed else ", small: not counted" if len(found) < small else ""
                lacking.append(f"{package} ({inside} of {len(found)} actors inside exported meshes){excused}")
                bad += not excused
        how = "by the tour's level names" if names[m] else "by place, the export names no levels"
        print(f"{level} ({m}): {len(packages)} packages with static mesh actors, {len(lacking)} NOT EXPORTED ({how})")
        for line in lacking:
            print("    " + line)
        if partly:
            print("    named by the tour, yet under nine tenths of their actors stand inside exported meshes, to be looked at: " + ", ".join(partly))
    if bad:
        print(f"NOT WHOLE: {bad} pieces were never exported. tour those levels again before baking")
    return 1 if bad else 0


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
    if sys.argv[2] == "pieces":
        sys.exit(pieces(sys.argv[1], sys.argv[3], set(sys.argv[4:])))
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
