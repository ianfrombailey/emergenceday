# Emergence Day

![decompiled](https://img.shields.io/badge/decompiled-100.00%25-blue)
![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus)
![CMake](https://img.shields.io/badge/build-CMake-064F8C?logo=cmake)
![Clang](https://img.shields.io/badge/compiler-Clang-262D3A?logo=llvm)
![Target](https://img.shields.io/badge/target-Xbox%20360-107C10)
![Host](https://img.shields.io/badge/builds%20on-macOS-000000?logo=apple)

Emergence Day is a decompilation of *Gears of War* for the Xbox 360. The project reconstructs the game's C++ source from `default.xex`.

This decompilation is non-matching. The code is meant to compile and behave like the original, and the compiled output does not match the original binary.

This is the `portvita` branch, the PlayStation Vita port. The port is in public beta. The branch is built on `portmac` and also keeps the macOS build. See [PlayStation Vita port](#playstation-vita-port) to install and play it.

> [!IMPORTANT]
> This repository contains no game files. You need your own copy of the game to build and run the project.

## Branches

| Branch | Contents |
|---|---|
| `main` | The decompilation only, with no port work. Builds on macOS but does not run the game. |
| `portmac` | The macOS port, built on `main`, with all the code changes that make the game playable. If you want to fork the project, this is most likely the branch to start from. |
| `portvita` | The PlayStation Vita port, built on `portmac`. It is in public beta. |

## PlayStation Vita port

### Requirements

- A Vita running HENkaku or Ensō, with **Enable Unsafe Homebrew** turned on in HENkaku Settings. The app uses the larger memory budget, which needs unsafe homebrew.
- A disc image (`.iso`) of the Xbox 360 release of Gears of War. It must be a whole image.
- About 8 GB free on `ux0:` for the image, plus room for saves.

The shader compiler (`libshacccg.suprx`) is not needed. Every shader ships compiled in the vpk.

### Install

1. Download `emergenceday.vpk` from the latest release on the Releases page and install it with VitaShell.
2. Copy the game's `.iso` into `ux0:data/emergenceday/`. Create the folder if it does not exist.
3. Start Emergence Day from the LiveArea.

An extracted copy of the disc also works in place of the `.iso`: put its files, with `default.xex` at the top, in `ux0:data/emergenceday/game/`.

### Controls

| Vita | Xbox 360 |
|---|---|
| Left stick | Left stick |
| Right stick | Right stick |
| Cross | A |
| Circle | B |
| Square | X |
| Triangle | Y |
| L | Left trigger |
| R | Right trigger |
| D-pad | D-pad |
| Start | Start |
| Select | Back |
| Rear touch, top left | Left bumper |
| Rear touch, top right | Right bumper |
| Rear touch, bottom left | Left stick click |
| Rear touch, bottom right | Right stick click |

The rear touch buttons are the four quarters of the middle of the rear pad. The outer edges, where hands hold the Vita, are ignored. The rear pad is off while a menu is open. In-game actions follow the Xbox 360 defaults for each button.

### Fixed behavior

- The render resolution follows the GPU load. It goes down to half of 960x544 on each axis when a frame takes longer than 30 frames a second allows, and back up when there is time to spare.
- The app uses the larger memory budget (365 MB of main memory).

### Files in `ux0:data/emergenceday`

| File | Contents |
|---|---|
| `*.iso` | The game image |
| `game/` | Optional. An extracted copy of the disc, read when there is no image. |
| `storage/` | Profiles, settings and saved games |
| `log.txt` | Log of the current run. `log_prev.txt` is the run before it. Include both when reporting a bug. |
| `dev.txt` | Optional. Development switches, one `NAME=value` per line. Leave it out for normal play. |

### Known issues

This is a beta. Hardware testing so far covers the first three levels of the campaign.

- The frame rate is below 30 frames a second in fights.
- The game can freeze for several seconds when it loads the next part of a level during play.
- Levels past the third have not been played on hardware.

## Status

<!-- progress -->
**100.00%** decompiled (6,491,952 / 6,491,952 bytes, 25,379 / 25,379 functions)
<!-- /progress -->

Progress is measured against the game's own code in `default.xex` and weighted by function size. The Xbox 360 system libraries and open source libraries built from their upstream source are excluded. The excluded address ranges are listed in `tools/progress.py`. Upstream functions mixed in with game code are listed one at a time in `progress/upstream.txt`.

A function counts as decompiled once it is implemented in `src/`, compiles, and is listed in `progress/done.txt`.

What has been tested:

- The macOS port runs the campaign levels with graphics and sound.
- The Vita port runs the first three levels of the campaign on hardware. The open problems are listed under [Known issues](#known-issues).

The ports replace the Xbox 360 client, renderer, audio and system calls with their own in `src/Port`.

To update the figure above, run:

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

Create the link in the repository root:

```
ln -s <game dir> game
```

The link is ignored by git. Game files must never be committed.

### 3. Build for macOS

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

### 4. Run on macOS

```
EDAY_GAME=$PWD/game ./build/src/Launcher/emergenceday
```

`EDAY_GAME` names the folder that holds `default.xex`. Without it the working folder is used. A connected game controller works. Profiles and saves are in `~/Library/Application Support/Emergence Day`, or in the folder `EDAY_STORAGE` names.

### 5. Build for the Vita

Requirements:

- [VitaSDK](https://vitasdk.org), with `VITASDK` set.
- vitaGL and vitaShaRK. The port relies on local changes to vitaGL that are not in this repository yet. `-DEDAY_VITAGL=<path to libvitaGL.a>` picks the library to link.

Build:

```
cmake -S . -B build-vita -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE=$VITASDK/share/vita.toolchain.cmake
cmake --build build-vita
```

The output is `build-vita/src/Launcher/emergenceday.vpk`.

A release vpk also ships three sets of files made from the game, which are not in the repository:

| CMake option | Contents |
|---|---|
| `EDAY_SHADER_PACK` | The compiled shaders, made in Vita3K. The shader compiler is shut on the console, so a shader that is not in the pack is not drawn. |
| `EDAY_BAKE_DIR` | A folder of `bake-*.bin`, one per level: the triangles that can be seen from where the player can go. `tools/level_bake` makes them. |
| `EDAY_THIN_PACK` | Thinned index lists of the levels' meshes |

### Troubleshooting

If linking fails with `unknown architecture arm64e.x1`, the installed macOS SDK is newer than the linker. Pass a matching SDK to CMake, for example:

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_OSX_SYSROOT=/Library/Developer/CommandLineTools/SDKs/MacOSX26.5.sdk
```

## Code requirements

The code must not depend on pointer size or byte order. The Xbox 360 is a 32-bit big-endian machine and the game data is stored big-endian. Ports run on 64-bit and 32-bit little-endian hardware.

## Repository layout

| Path | Contents |
|---|---|
| `src/` | Decompiled C++, one directory per engine module or library |
| `src/Core`, `src/Engine`, `src/GameFramework` | Unreal Engine 3 |
| `src/WarfareGame` | Game code |
| `src/XeDrv`, `src/XeAudio`, `src/XeVoice`, `src/XeSystem` | Xbox 360 client, viewport, audio, voice and system code |
| `src/PhysX`, `src/Bink`, `src/FaceFX` | The middleware inside the executable |
| `src/CRuntime` | The C and C++ runtime parts inside the executable |
| `src/Port` | The ports: shared graphics, audio and host code in `Gfx`, `Audio` and `Host`, and one folder per host (`Mac`, `Vita`) |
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

## Credits

- Rinnegatamante for vitaGL and vitaShaRK, and the Vita build of math-neon (by Lachlan Tychsen-Smith).
- The VitaSDK team for the toolchain.
- The Vita3K team. The shipped shaders are compiled in Vita3K.
- TheFloW and the HENkaku and Ensō teams, and VitaShell.
- antangelo for xdvdfs.
- Jean-loup Gailly and Mark Adler for zlib.
- The NSA's Ghidra team and zeroKilo for XEXLoaderWV. The decompilation was done with both.

*Gears of War* was developed by Epic Games and published by Microsoft Game Studios. This project is not affiliated with or endorsed by Epic Games, Microsoft or the owners of the game.
