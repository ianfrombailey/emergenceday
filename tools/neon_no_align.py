#!/usr/bin/env python3
# neon_no_align.py <objdump> <elf>: clears the alignment hint of every neon multiple-element load and store (vld1-4/vst1-4
# "[rN :64]" or ":128"), in place. the 360 code never needed aligned memory and the vita's allocators give 4 or 8 bytes, but gcc
# adds a hint wherever a type is declared on 16 (FMatrix and others): such an access faults on the console when the object lies
# on 8. vita3k does not check alignment, so it never shows there. only the instructions objdump names are touched.
import re
import struct
import subprocess
import sys

objdump, path = sys.argv[1], sys.argv[2]
data = bytearray(open(path, 'rb').read())

# where each loaded address is in the file
phoff, = struct.unpack_from('<I', data, 0x1c)
phentsize, phnum = struct.unpack_from('<HH', data, 0x2a)
segments = []
for i in range(phnum):
    kind, offset, vaddr, _, filesz, _, _, _ = struct.unpack_from('<8I', data, phoff + i * phentsize)
    if kind == 1:
        segments.append((vaddr, offset, filesz))


def file_offset(address):
    for vaddr, offset, size in segments:
        if vaddr <= address < vaddr + size:
            return offset + address - vaddr
    return None


listing = subprocess.run([objdump, '-d', '--no-show-raw-insn', path], capture_output=True, text=True, check=True).stdout
pattern = re.compile(r'^\s*([0-9a-f]+):\s+v(ld|st)[1-4]\.\d+\s.*\[\w+\s*:\s*(64|128|256)\]')
cleared = skipped = 0
for line in listing.splitlines():
    match = pattern.match(line)
    if not match:
        continue
    at = file_offset(int(match.group(1), 16))
    first, second = struct.unpack_from('<HH', data, at) if at is not None else (0, 0)
    # thumb-2 "advanced simd element or structure load/store", multiple elements: 1111 1001 0 D L 0, align in bits 5:4 of the second half
    if at is None or (first & 0xff90) != 0xf900 or not (second & 0x30):
        skipped += 1
        continue
    struct.pack_into('<H', data, at + 2, second & ~0x30)
    cleared += 1

open(path, 'wb').write(data)
print('neon alignment hints cleared: %d, left as they were: %d' % (cleared, skipped))
sys.exit(1 if skipped else 0)
