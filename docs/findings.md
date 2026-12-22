# Findings

What is known about `default.xex` and the game data so far.

## Engine

- Unreal Engine 3, engine version 2451, cooker version 32, package version 374 with licensee version 0.
- The game project is named WarGame. Its script packages are `WarfareGame` and `WarfareGameContentWeapons`.
- Class names in the config: client `XeDrv.XenonClient`, audio device `XeAudio.XeAudioDevice`, network driver `XeDrv.IpNetDriverXe`.

## Packages

Files in `WarGame/CookedXenon` have the extension `.xxx`. Most are compressed as a whole:

| Field (little endian) | Contents |
|---|---|
| u32 | magic `9E2A83C1` |
| u32 | chunk size, or the magic again for 128 KB |
| u32, u32 | compressed size, unpacked size |
| u32 pairs | compressed and unpacked size of each chunk |

Each chunk is an LZO1X stream. The unpacked package is big endian. `tools/xxx_unpack.py` unpacks one file. `WarfareGameContentWeapons.xxx` is stored without this wrapper.

## Script packages

| Package | Classes | Native classes | Structs | Native functions |
|---|---|---|---|---|
| Core | 8 | 8 | 37 | 205 |
| Engine | 950 | 834 | 223 | 845 |
| GameFramework | 2 | 2 | 0 | 0 |
| OnlineSubsystemLive | 1 | 1 | 9 | 73 |
| UnrealScriptTest | 66 | 17 | 11 | 6 |
| WarfareGame | 672 | 297 | 123 | 271 |
| WarfareGameContentWeapons | 17 | 0 | 1 | 0 |

`tools/layout-dump` writes every class and struct with its properties in link order. `tools/uscript-decompile` writes the UnrealScript source. Both read a folder of unpacked packages.

## Classes and natives

- `822ed768` is the `UClass` constructor for native classes. The executable registers 1,232 classes, listed with their sizes in `symbols/classes.csv`.
- The class layouts computed by `tools/class_layout.py` match the registered size of all 1,160 classes that have a script class.
- Native functions are listed in tables of name and function pairs. The names are UTF-16. `symbols/natives.csv` has the 1,042 functions.
- `GNatives` is at `82be41c0`, `GPropAddr` at `82bed214` and `GPropObject` at `82bed218`.
