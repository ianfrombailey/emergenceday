"""ship_bake.py <in folder> <out folder> [least share]: a tour's files (UnBakeTour.h) made ready for the package. copies whose
lists would leave out less than the share (20, in percent) go: the game draws those whole. both files of a level get a stamp,
which what a console adds to them later has to carry"""
import glob
import os
import struct
import sys
import zlib

SEEN, SEEN_VERSION, VIS = 0x4E454553, 8, 0x32534956


def ship_seen(data, least):
    magic, version, _, done, learned, numbers, sets, count = struct.unpack_from("<8I", data)
    if magic != SEEN or version != SEEN_VERSION:
        sys.exit("not a seen file of this version")
    at = 32 + done * 16
    begin_learned = at
    at += learned * 12
    end_learned = at
    at += numbers * 12
    for _ in range(sets):
        at += 4 + struct.unpack_from("<I", data, at)[0]
    head_end = at
    kept, out, triangles, unseen = 0, bytearray(), 0, 0
    last = -1
    for _ in range(count):
        key, tris, _ = struct.unpack_from("<QII", data, at)
        size = (tris + 7) // 8
        if key <= last:
            sys.exit("the copies are not in order")
        last = key
        seen = int.from_bytes(data[at + 16:at + 16 + size], "little").bit_count()
        triangles += tris
        if (tris - seen) * 100 >= tris * least:
            out += data[at:at + 16 + size]
            kept += 1
            unseen += tris - seen
        at += 16 + size
    if at != len(data):
        sys.exit(f"{len(data) - at} bytes too many")
    # (camera places are a console's own)
    body = data[32:begin_learned] + data[end_learned:head_end] + bytes(out)
    stamp = zlib.crc32(body) | 1
    print(f"  {done} nodes, {sets} sets; {kept} of {count} copies kept: {unseen} of {triangles} triangles left out before their neighbours ({100 * unseen // max(triangles, 1)}%)")
    return struct.pack("<8I", magic, version, stamp, done, 0, numbers, sets, kept) + body


def ship_vis(data):
    if struct.unpack_from("<I", data)[0] != VIS:
        sys.exit("not a visibility file of this version")
    things, _, nodes, done, names = struct.unpack_from("<5I", data, 8)
    print(f"  {things} things, {done} nodes with pictures for {names}")
    return data[:4] + struct.pack("<I", zlib.crc32(data[8:]) | 1) + data[8:]


def main():
    if len(sys.argv) not in (3, 4):
        sys.exit(__doc__)
    least = int(sys.argv[3]) if len(sys.argv) > 3 else 20
    os.makedirs(sys.argv[2], exist_ok=True)
    total = 0
    for path in sorted(glob.glob(os.path.join(sys.argv[1], "seen-*.bin")) + glob.glob(os.path.join(sys.argv[1], "vis-*.bin"))):
        data = open(path, "rb").read()
        name = os.path.basename(path)
        print(f"{name}: {len(data) // 1024} KB")
        shipped = ship_seen(data, least) if name.startswith("seen") else ship_vis(data)
        print(f"  shipped with {len(shipped) // 1024} KB")
        total += len(shipped)
        with open(os.path.join(sys.argv[2], name), "wb") as f:
            f.write(shipped)
    print(f"{total // 1024} KB in all")


if __name__ == "__main__":
    main()
