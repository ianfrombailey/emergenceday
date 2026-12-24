#include "EndianSwap.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>

#include "XeSystemXdk.h"

namespace XeSystem
{
namespace
{
// 8207de00: the bits of a texel for each format
constexpr u8 BitsPerTexel[64] = {1,  1,  8,  16, 16, 16, 32, 32, 8,  8,  16, 16, 16, 32, 32, 16, 32, 32, 4,  8,  8, 64, 32, 32, 16, 32, 64, 16, 32, 64, 16, 32,
                                 64, 32, 64, 128, 32, 64, 128, 8, 16, 16, 32, 8,  8,  16, 16, 16, 32, 8,  32, 4,  8, 8,  32, 32, 32, 96, 4,  4,  4,  4,  32, 32};

// 8294dea0: the pieces of one unit in the other order. to and from may be the same.
void SwapUnit(u8* to, const u8* from, SwapKind kind)
{
    if (!kind.PieceSize || kind.PieceSize == kind.UnitSize) {
        std::memmove(to, from, kind.UnitSize);
        return;
    }
    const u32 count = kind.UnitSize / kind.PieceSize;
    if (to == from) {
        for (u32 i = 0; i < count / 2; i++)
            std::swap_ranges(to + i * kind.PieceSize, to + (i + 1) * kind.PieceSize, to + (count - 1 - i) * kind.PieceSize);
        return;
    }
    for (u32 i = 0; i < count; i++)
        std::memcpy(to + i * kind.PieceSize, from + (count - 1 - i) * kind.PieceSize, kind.PieceSize);
}

struct BlockLayout {
    u32 Width, Height; // in texels
};
// the compressed formats keep some texels in one block
BlockLayout GetBlockLayout(u32 texel)
{
    if (texel == 11 || texel == 12)
        return {2, 1};
    if ((texel >= 18 && texel <= 20) || texel == 49 || (texel >= 51 && texel <= 53) || (texel >= 58 && texel <= 61))
        return {4, 4};
    return {1, 1};
}

SwapKind GetSwapKind(u32 endian, u32 bitsPerBlock)
{
    switch (endian) {
    case 1: return Swap8In16;
    case 2: return Swap8In32;
    case 3: return Swap16In32;
    default: return {static_cast<u16>(bitsPerBlock / 8), 0};
    }
}

// 8294ea98, 8294eae8: both pointers are set by whichever is called first
void PickAndHalveColors(void* to, const void* from, u32 width, u32 height, u32 pitch)
{
    GHalveColors = Xdk::HalveColorsVector;
    GHalveColorsAlpha = Xdk::HalveColorsAlphaVector;
    GHalveColors(to, from, width, height, pitch);
}
void PickAndHalveColorsAlpha(void* to, const void* from, u32 width, u32 height, u32 pitch)
{
    GHalveColorsAlpha = Xdk::HalveColorsAlphaVector;
    GHalveColors = Xdk::HalveColorsVector;
    GHalveColorsAlpha(to, from, width, height, pitch);
}
}  // namespace

HalvePicture GHalveColors = PickAndHalveColors;
HalvePicture GHalveColorsAlpha = PickAndHalveColorsAlpha;

// the original has two faster loops for cached memory without gaps, 8294dff8 for a copy and 8294e358 in place. they do the same.
void SwapEndian(void* to, const void* from, SwapKind kind, s32 stride, u32 count)
{
    if (!count || (!kind.PieceSize && to == from))
        return;
    u8* out = static_cast<u8*>(to);
    const u8* in = static_cast<const u8*>(from);
    std::ptrdiff_t step = stride;
    // from the end when the target lies ahead, so that nothing is read after it was written
    if ((out >= in) == (stride >= 0)) {
        const std::ptrdiff_t last = static_cast<std::ptrdiff_t>(count - 1) * stride;
        out += last;
        in += last;
        step = -step;
    }
    for (u32 i = 0; i < count; i++, out += step, in += step)
        SwapUnit(out, in, kind);
}

void SwapSurface(void* to, SurfacePitch toPitch, const void* from, SurfacePitch fromPitch, u32 width, u32 height, u32 depth, SurfaceFormat format,
                 u32 dimension)
{
    const u32 texel = format.GetTexel();
    u32 bits = BitsPerTexel[texel];
    if (format.IsTiled())
        AlignSurface(width, height, depth, bits, texel, dimension, 1);
    const BlockLayout block = GetBlockLayout(texel);
    const u32 columns = (width + block.Width - 1) / block.Width;
    const u32 rows = (height + block.Height - 1) / block.Height;
    bits *= block.Width * block.Height;

    if (bits < 8) // the formats of single bits have no bytes to turn
        return;
    const SwapKind kind = GetSwapKind(format.GetEndian(), bits);
    const u32 unitsPerBlock = bits / 8 / kind.UnitSize;
    const u32 blockMask = bits / 8 - 1;
    u8* out = static_cast<u8*>(to);
    const u8* in = static_cast<const u8*>(from);

    // small ones are done by rows, the gap at their end may belong to another level
    constexpr u32 LargestPacked = 16;
    if ((toPitch.Row & blockMask) || toPitch.Row != fromPitch.Row || width <= LargestPacked || height <= LargestPacked) {
        for (u32 slice = 0; slice < depth; slice++)
            for (u32 row = 0; row < rows; row++)
                SwapEndian(out + slice * toPitch.Slice + row * toPitch.Row, in + slice * fromPitch.Slice + row * fromPitch.Row, kind, kind.UnitSize,
                           unitsPerBlock * columns);
        return;
    }
    const u32 unitsPerSlice = unitsPerBlock * (toPitch.Row * 8 / bits) * rows;
    if (depth > 1 && !(toPitch.Slice & blockMask) && toPitch.Slice == fromPitch.Slice) {
        SwapEndian(out, in, kind, kind.UnitSize, unitsPerSlice * depth);
        return;
    }
    for (u32 slice = 0; slice < depth; slice++)
        SwapEndian(out + slice * toPitch.Slice, in + slice * fromPitch.Slice, kind, kind.UnitSize, unitsPerSlice);
}

void SwapVolume(void* to, SurfacePitch toPitch, const void* from, SurfacePitch fromPitch, u32 width, u32 height, u32 depth, SurfaceFormat format)
{
    SwapSurface(to, toPitch, from, fromPitch, width, height, depth, format, VolumeDimension);
}
}  // namespace XeSystem
