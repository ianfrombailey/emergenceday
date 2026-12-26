"""tour_list.py <CookedXenon folder> <out folder>: the checkpoints of the campaign's levels, a tour-<level>.txt each, as
WarBakeTour.cpp reads them: package, path and place of every checkpoint"""
import collections
import glob
import multiprocessing
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from xxx_unpack import MAGIC, lzo1x


class Reader:
    def __init__(self, data, at=0):
        self.data, self.at = data, at

    def int(self):
        self.at += 4
        return struct.unpack_from(">i", self.data, self.at - 4)[0]

    def skip(self, count):
        self.at += count

    def text(self):
        n = self.int()
        if n < 0:
            self.at -= 2 * n
            return self.data[self.at + 2 * n:self.at].decode("utf-16-be")[:-1]
        self.at += n
        return self.data[self.at - n:self.at - 1].decode("latin1") if n else ""


def summary(data):
    r = Reader(data)
    r.int()
    s = {"version": r.int() & 0xFFFF, "header": r.int()}
    r.text()
    r.int()
    s["names"], s["name_at"], s["exports"], s["export_at"], s["imports"], s["import_at"] = [r.int() for _ in range(6)]
    r.at += 16
    r.skip(r.int() * (12 if s["version"] >= 0x142 else 8))
    r.at += 8 if s["version"] >= 0x115 else 4
    r.int()
    s["chunks"] = [tuple(r.int() for _ in range(4)) for _ in range(r.int())]
    s["end"] = r.at
    return s


def unpack(data, s, header_only):
    """the package as its offsets count, its compressed chunks unpacked"""
    out = bytearray(data[:s["end"]])
    for to, _, at, _ in s["chunks"]:
        out = out[:to] + bytes(max(to - len(out), 0))
        _, block, _, size = struct.unpack_from(">4I", data, at)
        count = (size + (0x20000 if block == MAGIC else block) - 1) // (0x20000 if block == MAGIC else block)
        pos = at + 16 + 8 * count
        for i in range(count):
            packed, full = struct.unpack_from(">2I", data, at + 16 + 8 * i)
            out += lzo1x(data[pos:pos + packed], full)
            pos += packed
            if header_only and len(out) >= s["header"]:
                return bytes(out)
    return bytes(out)


def checkpoints(path):
    data = open(path, "rb").read()
    if len(data) < 128:
        return []
    s = summary(data)
    if b"WarCheckpoint\0" not in unpack(data, s, True):
        return []
    data = unpack(data, s, False)
    r = Reader(data, s["name_at"])
    names = []
    for _ in range(s["names"]):
        names.append(r.text())
        r.at += 8

    def name():
        text, number = names[r.int()], r.int()
        return text + (f"_{number - 1}" if number else "")

    r.at = s["import_at"]
    imports = []
    for _ in range(s["imports"]):
        r.at += 20
        imports.append(name())
    r.at = s["export_at"]
    found = []
    for _ in range(s["exports"]):
        kind = r.int()
        r.at += 8
        own = name()
        r.at += 12
        size = r.int()
        at = r.int() if size else 0
        r.skip(12 * r.int() + 4)
        if s["version"] >= 0x142:
            r.skip(4 * r.int() + 16)
        if kind < 0 and imports[-kind - 1] == "WarCheckpoint":
            # the property: name, type, size, index, the struct's name, three floats
            place = data.find(struct.pack(">ii", names.index("Location"), 0), at, at + size)
            if place < 0:
                sys.exit(f"{path}: {own} has no place")
            found.append((own, struct.unpack_from(">3f", data, place + 32)))
    package = os.path.basename(path)[:-4]
    return [(package, f"{package}.TheWorld.PersistentLevel.{own}", place) for own, place in found]


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    paths = sorted(glob.glob(os.path.join(sys.argv[1], "SP_*.xxx")))
    levels = collections.defaultdict(list)
    with multiprocessing.Pool(4) as pool:
        for found in pool.imap(checkpoints, paths, 8):
            for package, path, place in found:
                level = package if package.endswith("_P") else "SP_" + package.split("_")[1] + "_P"
                levels[level.lower()].append((package, path, place))
    for level, found in sorted(levels.items()):
        found.sort(key=lambda c: [int(t) if t.isdigit() else t for t in re.split(r"(\d+)", c[1])])
        with open(os.path.join(sys.argv[2], f"tour-{level}.txt"), "w") as f:
            for package, path, place in found:
                f.write(f"{package} {path} {place[0]:.1f} {place[1]:.1f} {place[2]:.1f}\n")
        print(f"{level}: {len(found)} checkpoints")


if __name__ == "__main__":
    main()
