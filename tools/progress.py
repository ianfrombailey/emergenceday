#!/usr/bin/env python3
"""
decomp progress: bytes of game code decompiled into src/ divided by total game code bytes.

usage: tools/progress.py [--readme]
  --readme  also writes the result into README.md between the progress markers
"""
import csv
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
FUNCTIONS = ROOT / "progress" / "functions.csv"
DONE = ROOT / "progress" / "done.txt"
UPSTREAM = ROOT / "progress" / "upstream.txt"
FUNCLETS = ROOT / "progress" / "funclets.txt"
README = ROOT / "README.md"

# address ranges in .text the port does not decompile: xbox 360 system libraries, and open source libraries
# that are built from upstream source instead. fill in as the layout gets mapped, one "(lo, hi),  # what" per range.
EXCLUDED = [
    (0x8221E748, 0x8223F090),  # xdk: direct3d, the part that is linked next to the code that draws
    (0x825E5610, 0x828E6C80),  # xdk: shader disassembler, xaudio, xapi, direct3d, d3dx with its shader compiler, media, then the c runtime
    (0x82AC61C4, 0x82AC7000),  # xdk: import stubs
    (0x82AC7000, 0x82AE7000),  # xdk: media decoder sections
]


def is_excluded(address):
    return any(lo <= address < hi for lo, hi in EXCLUDED)


def load_addresses(path):
    """first column of each line as a hex address, "#" starts a comment."""
    if not path.exists():
        return set()
    addresses = set()
    for line in path.read_text().splitlines():
        line = line.split("#", 1)[0].strip()
        if line:
            addresses.add(int(line.split()[0], 16))
    return addresses


def main():
    done = load_addresses(DONE)
    # the compiler's unwind funclets are part of the function before them
    if FUNCLETS.exists():
        for line in FUNCLETS.read_text().splitlines():
            line = line.split("#", 1)[0].split()
            if len(line) >= 2 and int(line[1], 16) in done:
                done.add(int(line[0], 16))
    # upstream library template code that sits between game functions is excluded one function at a time
    upstream = load_addresses(UPSTREAM)
    total_bytes = done_bytes = total_funcs = done_funcs = 0
    known = set()

    with FUNCTIONS.open() as f:
        for row in csv.DictReader(f):
            address = int(row["address"], 16)
            if is_excluded(address) or address in upstream:
                continue
            size = int(row["size"])
            known.add(address)
            total_bytes += size
            total_funcs += 1
            if address in done:
                done_bytes += size
                done_funcs += 1

    unknown = done - known
    if unknown:
        print("warning: done.txt has addresses that aren't game functions: " + ", ".join(f"{a:08x}" for a in sorted(unknown)))

    percent = 100 * done_bytes / total_bytes if total_bytes else 0.0
    summary = (
        f"**{percent:.2f}%** decompiled "
        f"({done_bytes:,} / {total_bytes:,} bytes, {done_funcs:,} / {total_funcs:,} functions)"
    )
    print(summary.replace("**", ""))

    if "--readme" in sys.argv:
        text = README.read_text()
        new = re.sub(
            r"(<!-- progress -->).*?(<!-- /progress -->)",
            lambda m: f"{m.group(1)}\n{summary}\n{m.group(2)}",
            text,
            flags=re.S,
        )
        new = re.sub(r"(img\.shields\.io/badge/decompiled-)[\d.]+(%25)", lambda m: f"{m.group(1)}{percent:.2f}{m.group(2)}", new)
        if new == text and summary not in text:
            sys.exit("error: progress markers not found in README.md")
        README.write_text(new)


if __name__ == "__main__":
    main()
