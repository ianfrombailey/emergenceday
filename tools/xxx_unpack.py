#!/usr/bin/env python3
"""
unpacks a fully compressed Unreal Engine 3 package from the disc (.xxx) into the plain big endian package.

    xxx_unpack.py <in.xxx> <out.xxx>

file layout, little endian: magic, chunk size (the magic again means 128 KB), compressed size, unpacked size, then
one compressed/unpacked size pair per chunk, then the chunks. every chunk is an LZO1X stream.
"""
import struct
import sys

MAGIC = 0x9E2A83C1


def lzo1x(src, size):
    out = bytearray()
    ip = 0

    def run(base):
        nonlocal ip
        n = 0
        while src[ip] == 0:
            n += 255
            ip += 1
        n += base + src[ip]
        ip += 1
        return n

    def copy(dist, n):
        start = len(out) - dist
        if dist <= 0 or start < 0:
            raise ValueError("bad match distance")
        if dist >= n:
            out.extend(out[start:start + n])
        else:
            pat = bytes(out[start:])
            out.extend((pat * (n // dist + 1))[:n])

    # state is the number of literals the last instruction copied: 0, 1 to 3, or 4 for a long run
    state = 0
    if src[0] > 17:
        n = src[0] - 17
        ip = 1
        out += src[ip:ip + n]
        ip += n
        state = min(n, 4)
    while True:
        t = src[ip]
        ip += 1
        if t < 16:
            if state == 0:
                n = 3 + t if t else run(18)
                out += src[ip:ip + n]
                ip += n
                state = 4
                continue
            h = src[ip]
            ip += 1
            if state == 4:
                copy((h << 2) + (t >> 2) + 2049, 3)
            else:
                copy((h << 2) + (t >> 2) + 1, 2)
            state = t & 3
        elif t >= 64:
            h = src[ip]
            ip += 1
            copy((h << 3) + ((t >> 2) & 7) + 1, (t >> 5) + 1)
            state = t & 3
        else:
            if t >= 32:
                n = (t & 31) + 2 if t & 31 else run(33)
                base = 1
            else:
                n = (t & 7) + 2 if t & 7 else run(9)
                base = 16384 + ((t & 8) << 11)
            d = src[ip] | src[ip + 1] << 8
            ip += 2
            dist = base + (d >> 2)
            if t < 32 and dist == 16384:
                break
            copy(dist, n)
            state = d & 3
        if state:
            out += src[ip:ip + state]
            ip += state
    if len(out) != size or ip != len(src):
        raise ValueError(f"chunk gave {len(out)} of {size} bytes, read {ip} of {len(src)}")
    return out


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    data = open(sys.argv[1], "rb").read()
    magic, chunk, packed, size = struct.unpack_from("<4I", data)
    if magic != MAGIC:
        sys.exit(f"{sys.argv[1]} is not a compressed package")
    if chunk == MAGIC:
        chunk = 0x20000
    count = (size + chunk - 1) // chunk
    pos = 16 + 8 * count
    out = bytearray()
    for i in range(count):
        c, u = struct.unpack_from("<2I", data, 16 + 8 * i)
        out += lzo1x(data[pos:pos + c], u)
        pos += c
    if len(out) != size:
        sys.exit(f"unpacked {len(out)} of {size} bytes")
    with open(sys.argv[2], "wb") as f:
        f.write(out)
    print(f"{sys.argv[2]}: {size} bytes")


if __name__ == "__main__":
    main()
