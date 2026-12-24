#include "BinkBundles.h"

#include <algorithm>
#include <cstring>

#include "BinkTables.h"

namespace
{
// 82aecbd8: merges two lists, a set bit takes from the second one; the result is the number of bits used
u32 Merge(u32 bits, u8* dest, const u8* first, const u8* second, int size)
{
    int firstLeft = size;
    int secondLeft = size;
    u32 used = 0;
    while (firstLeft && secondLeft)
    {
        ++used;
        if (bits & 1)
        {
            *dest++ = *second++;
            --secondLeft;
        }
        else
        {
            *dest++ = *first++;
            --firstLeft;
        }
        bits >>= 1;
    }
    std::memcpy(dest, first, firstLeft);
    std::memcpy(dest + firstLeft, second, secondLeft);
    return used;
}

u8 ReadSymbol(BINKBITS& bits, const BINKTREE& tree)
{
    const u8 code = tree.Codes[bits.Peek(tree.Bits)];
    bits.Read(code >> 4);
    return tree.Symbols[code & 15];
}

// starts a row: the number of its values, 0 when there is nothing to read
u32 ReadCount(BINKBUNDLE& bundle, BINKBITS& bits, u32 valueSize = 1)
{
    if (bundle.Read != bundle.End)
        return 0;
    const u32 count = bits.Read(bundle.CountBits);
    bundle.Read = bundle.Buffer;
    bundle.End = bundle.Buffer + static_cast<size_t>(count) * valueSize;
    // an empty row ends the bundle: the positions never meet again
    if (count == 0)
        bundle.Read += 4;
    return count;
}

template <class Convert>
void ReadColorRow(BINKBUNDLE& bundle, BINKBITS& bits, BINKCOLORTREES& trees, Convert convert)
{
    const u32 count = ReadCount(bundle, bits);
    if (count == 0)
        return;
    const bool same = bits.Bit();
    u8* dest = bundle.Buffer;
    for (u32 i = 0; i < (same ? 1 : count); ++i)
    {
        trees.Last = ReadSymbol(bits, trees.Trees[trees.Last]);
        dest[i] = convert(static_cast<u8>(trees.Last << 4 | ReadSymbol(bits, bundle.Tree)));
    }
    if (same)
        std::memset(dest, dest[0], count);
}
}  // namespace

void BinkReadTree(BINKBITS* bits, BINKTREE* tree)
{
    const u32 index = bits->Read(4);
    tree->Codes = kTreeCodes + kTreeStarts[index];
    tree->Bits = kTreeBits[index];
    u8* symbols = tree->Symbols;
    for (u32 i = 0; i < 16; ++i)
        symbols[i] = static_cast<u8>(i);
    if (index == 0)
        return;
    if (bits->Bit())
    {
        // the first symbols, then the others in their order
        const u32 last = bits->Read(3);
        u32 unused = 0xffff;
        for (u32 i = 0; i <= last; ++i)
        {
            symbols[i] = static_cast<u8>(bits->Read(4));
            unused &= ~(1u << symbols[i]);
        }
        u8* dest = symbols + last + 1;
        for (u32 i = 0; i < 16 && dest < symbols + 16; ++i)
        {
            if (unused >> i & 1)
                *dest++ = static_cast<u8>(i);
        }
        return;
    }
    // sorted lists of twice the size each time
    const u32 levels = bits->Read(2) + 1;
    for (u32 level = 0; level < levels; ++level)
    {
        const int size = 1 << level;
        u8 from[16];
        std::memcpy(from, symbols, sizeof(from));
        for (int i = 0; i < 16; i += 2 * size)
            bits->Read(Merge(bits->Peek(2 * size - 1), symbols + i, from + i, from + i + size, size));
    }
}

void BinkReadBlockTypes(BINKBUNDLE* bundle, BINKBITS* from)
{
    BINKLOCALBITS held(from);
    BINKBITS* const bits = &held.Local;
    static constexpr u8 kRunLengths[4] = {4, 8, 12, 32};
    u32 count = ReadCount(*bundle, *bits);
    if (count == 0)
        return;
    u8* dest = bundle->Buffer;
    if (bits->Bit())
    {
        std::memset(dest, static_cast<int>(bits->Read(4)), count);
        return;
    }
    u8 last = 0;
    u8* const end = dest + count;
    while (dest < end)
    {
        const u8 symbol = ReadSymbol(*bits, bundle->Tree);
        if (symbol < 12)
        {
            last = symbol;
            *dest++ = symbol;
            continue;
        }
        const size_t run = std::min<size_t>(kRunLengths[symbol - 12], end - dest);
        std::memset(dest, last, run);
        dest += run;
    }
}

void BinkReadSignedColors(BINKBUNDLE* bundle, BINKBITS* from, BINKCOLORTREES* trees)
{
    BINKLOCALBITS held(from);
    BINKBITS* const bits = &held.Local;
    const auto convert = [](u8 value)
    {
        const int magnitude = value & 0x7f;
        return static_cast<u8>((value & 0x80 ? -magnitude : magnitude) + 0x80);
    };
    ReadColorRow(*bundle, *bits, *trees, convert);
}

void BinkReadColors(BINKBUNDLE* bundle, BINKBITS* from, BINKCOLORTREES* trees)
{
    BINKLOCALBITS held(from);
    BINKBITS* const bits = &held.Local;
    ReadColorRow(*bundle, *bits, *trees, [](u8 value) { return value; });
}

void BinkReadRuns(BINKBUNDLE* bundle, BINKBITS* from)
{
    BINKLOCALBITS held(from);
    BINKBITS* const bits = &held.Local;
    const u32 count = ReadCount(*bundle, *bits);
    if (count == 0)
        return;
    u8* dest = bundle->Buffer;
    if (bits->Bit())
    {
        std::memset(dest, static_cast<int>(bits->Read(4)), count);
        return;
    }
    for (u32 i = 0; i < count; ++i)
        dest[i] = ReadSymbol(*bits, bundle->Tree);
}

void BinkReadPatterns(BINKBUNDLE* bundle, BINKBITS* from)
{
    BINKLOCALBITS held(from);
    BINKBITS* const bits = &held.Local;
    const u32 count = ReadCount(*bundle, *bits);
    for (u32 i = 0; i < count; ++i)
    {
        const u8 low = ReadSymbol(*bits, bundle->Tree);
        bundle->Buffer[i] = static_cast<u8>(ReadSymbol(*bits, bundle->Tree) << 4 | low);
    }
}

void BinkReadMotion(BINKBUNDLE* bundle, BINKBITS* from)
{
    BINKLOCALBITS held(from);
    BINKBITS* const bits = &held.Local;
    const u32 count = ReadCount(*bundle, *bits);
    if (count == 0)
        return;
    const auto sign = [bits](int value) { return value && bits->Bit() ? -value : value; };
    u8* dest = bundle->Buffer;
    if (bits->Bit())
    {
        std::memset(dest, sign(static_cast<int>(bits->Read(4))), count);
        return;
    }
    for (u32 i = 0; i < count; ++i)
        dest[i] = static_cast<u8>(sign(ReadSymbol(*bits, bundle->Tree)));
}

void BinkReadDcs(BINKBUNDLE* bundle, BINKBITS* from)
{
    BINKLOCALBITS held(from);
    BINKBITS* const bits = &held.Local;
    const u32 count = ReadCount(*bundle, *bits, sizeof(s16));
    if (count == 0)
        return;
    const auto sign = [bits](s32 value) { return value && bits->Bit() ? -value : value; };
    s32 value = bundle->Signed ? sign(static_cast<s32>(bits->Read(bundle->StartBits - 1))) : static_cast<s32>(bits->Read(bundle->StartBits));
    s16* dest = reinterpret_cast<s16*>(bundle->Buffer);
    *dest++ = static_cast<s16>(value);
    // the others as differences, in groups of eight with one size
    for (u32 left = count - 1; left;)
    {
        const u32 group = std::min(left, 8u);
        const u32 size = bits->Read(4);
        if (size == 0)
        {
            BinkFillWords(reinterpret_cast<u16*>(dest), static_cast<u16>(value), group);
        }
        else
        {
            for (u32 i = 0; i < group; ++i)
            {
                value += sign(static_cast<s32>(bits->Read(size)));
                dest[i] = static_cast<s16>(value);
            }
        }
        dest += group;
        left -= group;
    }
}
