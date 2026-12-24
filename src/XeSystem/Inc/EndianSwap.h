// turns the bytes of memory and of textures around.
#pragma once

#include "Decomp.h"

namespace XeSystem
{
// how many bytes one unit has and how long the pieces are that change places in it. a piece of 0 only copies.
struct SwapKind {
    u16 UnitSize;
    u16 PieceSize;
};
constexpr SwapKind Swap8In16 = {2, 1};
constexpr SwapKind Swap8In32 = {4, 1};
constexpr SwapKind Swap16In32 = {4, 2};

// stride is the way from one unit to the next, on both sides. the two ranges may overlap.
void SwapEndian(void* to, const void* from, SwapKind kind, s32 stride, u32 count); // 8294e648

// the low bits of a texture format: what a texel is, how its bytes lie, and whether it is in tiles
struct SurfaceFormat {
    u32 Value;

    u32 GetTexel() const { return Value & 0x3f; }
    u32 GetEndian() const { return Value >> 6 & 3; }
    bool IsTiled() const { return Value & 0x100; }
};
struct SurfacePitch {
    u32 Row, Slice; // in bytes
};
// for a texture of any format. the sizes are in texels. the dimension says how a tiled one is laid out.
void SwapSurface(void* to, SurfacePitch toPitch, const void* from, SurfacePitch fromPitch, u32 width, u32 height, u32 depth, SurfaceFormat format,
                 u32 dimension); // 8294e7d8
constexpr u32 VolumeDimension = 2;
void SwapVolume(void* to, SurfacePitch toPitch, const void* from, SurfacePitch fromPitch, u32 width, u32 height, u32 depth, SurfaceFormat format); // 8294ea58

// 8221e960: makes the sizes those of whole tiles. returns the bytes they take.
u32 AlignSurface(u32& width, u32& height, u32& depth, u32 bitsPerTexel, u32 texel, u32 dimension, u32 isTiled);

// make a picture half as large in both directions. the first call picks the routines for the processor.
using HalvePicture = void (*)(void* to, const void* from, u32 width, u32 height, u32 pitch);
extern HalvePicture GHalveColors;      // 82bb593c
extern HalvePicture GHalveColorsAlpha; // 82bb5940
}  // namespace XeSystem
