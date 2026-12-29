# Emergence Day

![decompiled](https://img.shields.io/badge/decompiled-100.00%25-blue)
![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus)
![CMake](https://img.shields.io/badge/build-CMake-064F8C?logo=cmake)
![Clang](https://img.shields.io/badge/compiler-Clang-262D3A?logo=llvm)
![Target](https://img.shields.io/badge/target-Xbox%20360-107C10)
![Host](https://img.shields.io/badge/builds%20on-macOS-000000?logo=apple)

Emergence Day is a work-in-progress decompilation of *Gears of War* for the Xbox 360. The project reconstructs the game's C++ source from `default.xex`.

This decompilation is non-matching.

> [!IMPORTANT]
> This repository contains no game files. You need your own copy of the game to build and run the project.

## Status

<!-- progress -->
**100.00%** decompiled (6,491,952 / 6,491,952 bytes, 25,379 / 25,379 functions)
<!-- /progress -->

Progress is measured against the game's own code in `default.xex` and weighted by function size. The Xbox 360 system libraries and open source libraries built from their upstream source are excluded. The excluded address ranges are listed in `tools/progress.py`. Upstream functions mixed in with game code are listed one at a time in `progress/upstream.txt`.

A function counts as decompiled once it is implemented in `src/`, compiles, and is listed in `progress/done.txt`. To update the figure above, run:

```
python3 tools/progress.py --readme
```

## Target

| | |
|---|---|
| Game | Gears of War |
| Release | Disc, World (En, Fr, De, Es, It, Zh, Ko), no title update |
| Executable | `default.xex` |
| SHA-256 | `df1041da72d2b947e3bb2f701a19fde9e84488dc848fea2decd6d43434efe2d1` |
| Entry point | `82612bf0` |
| Functions | 30,487 (9,655,158 bytes) |
| Engine | Unreal Engine 3, build 2451, package version 374 |

## Building

### Requirements

- macOS with the Xcode Command Line Tools
- CMake and Ninja:

  ```
  brew install cmake ninja
  ```

- Your own copy of the game

### 1. Extract the game

The game ships on disc. Unpack the disc image with [xdvdfs](https://github.com/antangelo/xdvdfs):

```
cargo install xdvdfs-cli
xdvdfs unpack "<path to iso>" <game dir>
```

### 2. Link the game files

Create the links in the repository root:

```
ln -s <game dir> game
```

The links are ignored by git. Game files must never be committed.

### 3. Build

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

### 4. Run

```
./build/src/Launcher/emergenceday
```

## Code requirements

The code must not depend on pointer size or byte order. The Xbox 360 is a 32-bit big-endian machine and the game data is stored big-endian. Ports run on 64-bit and 32-bit little-endian hardware.

## Repository layout

| Path | Contents |
|---|---|
| `src/` | Decompiled C++ |
| `docs/` | Findings on the executable, engine and file formats |
| `tools/` | Extraction, analysis and progress scripts |
| `symbols/` | Names recovered for functions and data |
| `progress/` | Function list exported from Ghidra, finished functions, and excluded upstream functions |
| `game/` | Link to your extracted game files, ignored by git |

## Analysis

Analysis is done in Ghidra with the [XEXLoaderWV](https://github.com/zeroKilo/XEXLoaderWV) extension. The Ghidra project is kept outside the repository. To create it:

```
tools/ghidra_import.sh
```

Scripts in `tools/ghidra/` run against the project with `tools/ghidra.sh <Script.java> [args]`. Addresses are hex without `0x`.

Each `tools/ghidra.sh` run starts Ghidra and loads the project, which takes several seconds. For many queries, keep the project open in a server instead. It needs Python 3.13 (`brew install python@3.13`) for PyGhidra. Create its virtual environment once, then start the server and send scripts to it:

```
tools/server/setup.sh
tools/ghidra_server.sh
tools/gs.sh <Script.java> [args]
```

The server is read-only unless started with `--write`. While it runs it holds the project, so `tools/ghidra.sh` cannot open it. Stop it with `tools/gs.sh --stop`.

With the server running, `tools/export_cache.sh` writes the decompiled code, disassembly, references, strings and function list of the whole program to `cache/` in the Ghidra project folder. `tools/cache.sh` then reads the cache without Ghidra, for example `tools/cache.sh fn <addr>`, `tools/cache.sh callers <addr>` or `tools/cache.sh undone <lo> <hi>`. The cache is a snapshot, so export again after renaming functions in Ghidra.

`tools/bsim_matches.sh <out dir>` compares every function with a [BSim](https://github.com/NationalSecurityAgency/ghidra/tree/master/Ghidra/Features/BSim) database of functions from earlier decompilations. `report.csv` in the output folder lists the best match for each function and what that function is in the project it came from: decompiled, named, an upstream library function, or a name Ghidra gave it. The report does not change any files in this repository.
