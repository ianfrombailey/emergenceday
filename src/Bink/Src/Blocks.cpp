#include "BinkBlocks.h"

#include <cstdlib>
#include <cstring>
#if defined(__ARM_NEON)
#include <arm_neon.h>
#endif

#include "BinkQuant.h"

namespace
{
// the coefficients are coded in groups of four, two by two. this is the first one of every pair of the block, row by row.
constexpr u8 kPairOrder[32] = {
    0,  4,  8,  12, 2,  6,  10, 14,  //
    24, 44, 16, 20, 26, 46, 18, 22,  //
    28, 32, 48, 52, 30, 34, 50, 54,  //
    36, 40, 56, 60, 38, 42, 58, 62,
};

// the list of the groups still to look at, for every bit level. an entry is the first coefficient and what it stands for.
enum ENTRY : u8
{
    ENTRY_GROUPS = 0,  // a group, and three more behind it
    ENTRY_SPLIT = 1,   // the three groups behind a group
    ENTRY_GROUP = 2,
    ENTRY_SINGLE = 3,
};

constexpr u8 Entry(u32 coefficient, ENTRY kind)
{
    return static_cast<u8>(coefficient << 2 | kind);
}

// one pass over the list: emit takes the coefficients that start at this level
template <class Emit>
bool ReadLevel(BINKBITS& bits, u8*& first, u8*& last, Emit emit)
{
    u8* entry = first;
    while (entry < last)
    {
        const u8 value = *entry;
        if (value == 0 || !bits.Bit())
        {
            ++entry;
            continue;
        }
        const u32 coefficient = value >> 2;
        switch (value & 3)
        {
        case ENTRY_GROUPS:
            *entry = Entry(coefficient + 4, ENTRY_SPLIT);
            break;
        case ENTRY_SPLIT:
            *entry = Entry(coefficient, ENTRY_GROUP);
            *last++ = Entry(coefficient + 4, ENTRY_GROUP);
            *last++ = Entry(coefficient + 8, ENTRY_GROUP);
            *last++ = Entry(coefficient + 12, ENTRY_GROUP);
            continue;
        case ENTRY_GROUP:
            *entry++ = 0;
            break;
        case ENTRY_SINGLE:
            if (!emit(coefficient))
                return false;
            *entry++ = 0;
            continue;
        }
        for (u32 i = coefficient; i < coefficient + 4; ++i)
        {
            if (bits.Bit())
                *--first = Entry(i, ENTRY_SINGLE);
            else if (!emit(i))
                return false;
        }
    }
    return true;
}

// 82af6f88: bit planes from the top one down, until more than count bits are set
void ReadResidue(s8* block, BINKBITS* from, s32 count)
{
    BINKLOCALBITS held(from);
    BINKBITS* const bits = &held.Local;
    u8 list[236];
    u8* first = list + 76;
    u8* last = first + 4;
    first[0] = Entry(4, ENTRY_GROUPS);
    first[1] = Entry(24, ENTRY_GROUPS);
    first[2] = Entry(44, ENTRY_GROUPS);
    first[3] = Entry(0, ENTRY_GROUP);
    u8 used[64];
    s32 usedCount = 0;
    s32 done = 0;
    const u32 planes = bits->Read(3) + 1;
    for (s32 mask = 1 << (planes - 1); mask; mask >>= 1)
    {
        for (s32 i = 0; i < usedCount; ++i)
        {
            if (!bits->Bit())
                continue;
            s8& value = block[used[i]];
            value = static_cast<s8>(value + (value < 0 ? -mask : mask));
            if (done++ == count)
                return;
        }
        const auto emit = [&](u32 coefficient)
        {
            used[usedCount++] = static_cast<u8>(coefficient);
            block[coefficient] = static_cast<s8>(bits->Bit() ? -mask : mask);
            return done++ != count;
        };
        if (!ReadLevel(*bits, first, last, emit))
            return;
    }
}

// dev aid: EDAY_BINK_SCALAR=1 transforms without neon
// (asked at the first block: the values of a file are made before dev.txt is read)
bool ScalarTransform()
{
    static const bool scalar = std::getenv("EDAY_BINK_SCALAR") != nullptr;
    return scalar;
}

constexpr s32 Scale(s32 value, s32 factor)
{
    return value * factor >> 11;
}

// the eight point inverse transform; store gets the output number and the value
template <class Store>
void Transform(const s32 (&in)[8], Store store)
{
    const s32 x0 = in[0] + in[4];
    const s32 x1 = in[0] - in[4];
    const s32 x2 = in[2] + in[6];
    const s32 x3 = Scale(in[2] - in[6], 2896) - x2;
    const s32 e0 = x0 + x2;
    const s32 e1 = x1 + x3;
    const s32 e2 = x1 - x3;
    const s32 e3 = x0 - x2;

    const s32 y0 = in[5] + in[3];
    const s32 y1 = in[5] - in[3];
    const s32 y2 = in[1] + in[7];
    const s32 y3 = in[1] - in[7];
    const s32 turn = Scale(y3 + y1, 3784);
    const s32 o0 = y2 + y0;
    const s32 o1 = Scale(y1, -5352) - o0 + turn;
    const s32 o2 = Scale(y2 - y0, 2896) - o1;
    const s32 o3 = Scale(y3, 2217) - turn + o2;

    store(0, e0 + o0);
    store(1, e1 + o1);
    store(2, e2 + o2);
    store(3, e3 - o3);
    store(4, e3 + o3);
    store(5, e2 - o2);
    store(6, e1 - o1);
    store(7, e0 - o0);
}

#if defined(__ARM_NEON)
// the same transform four lanes at a time, with the same
// wrapping products, arithmetic shifts and low byte as the scalar code, so the pixels are the same
inline int32x4_t ScaleV(int32x4_t value, s32 factor)
{
    return vshrq_n_s32(vmulq_n_s32(value, factor), 11);
}

template <class Store>
void TransformV(const int32x4_t (&in)[8], Store store)
{
    const int32x4_t x0 = vaddq_s32(in[0], in[4]);
    const int32x4_t x1 = vsubq_s32(in[0], in[4]);
    const int32x4_t x2 = vaddq_s32(in[2], in[6]);
    const int32x4_t x3 = vsubq_s32(ScaleV(vsubq_s32(in[2], in[6]), 2896), x2);
    const int32x4_t e0 = vaddq_s32(x0, x2);
    const int32x4_t e1 = vaddq_s32(x1, x3);
    const int32x4_t e2 = vsubq_s32(x1, x3);
    const int32x4_t e3 = vsubq_s32(x0, x2);

    const int32x4_t y0 = vaddq_s32(in[5], in[3]);
    const int32x4_t y1 = vsubq_s32(in[5], in[3]);
    const int32x4_t y2 = vaddq_s32(in[1], in[7]);
    const int32x4_t y3 = vsubq_s32(in[1], in[7]);
    const int32x4_t turn = ScaleV(vaddq_s32(y3, y1), 3784);
    const int32x4_t o0 = vaddq_s32(y2, y0);
    const int32x4_t o1 = vaddq_s32(vsubq_s32(ScaleV(y1, -5352), o0), turn);
    const int32x4_t o2 = vsubq_s32(ScaleV(vsubq_s32(y2, y0), 2896), o1);
    const int32x4_t o3 = vaddq_s32(vsubq_s32(ScaleV(y3, 2217), turn), o2);

    store(0, vaddq_s32(e0, o0));
    store(1, vaddq_s32(e1, o1));
    store(2, vaddq_s32(e2, o2));
    store(3, vsubq_s32(e3, o3));
    store(4, vaddq_s32(e3, o3));
    store(5, vsubq_s32(e2, o2));
    store(6, vsubq_s32(e1, o1));
    store(7, vsubq_s32(e0, o0));
}

// the block's 64 output bytes, row by row
void InverseTransformV(const s16* block, const s32* quant, u8 (&out)[64])
{
    // the columns pass (lanes: four columns), kept turned (column major) for the rows pass
    alignas(16) s32 turned[64];
    for (int half = 0; half < 2; ++half)
    {
        int32x4_t in[8];
        for (int y = 0; y < 8; ++y)
            in[y] = vshrq_n_s32(vmulq_s32(vld1q_s32(quant + y * 8 + half * 4), vmovl_s16(vld1_s16(block + y * 8 + half * 4))), 11);
        TransformV(in, [&](int y, int32x4_t result) {
            s32* to = turned + half * 4 * 8 + y;
            vst1q_lane_s32(to, result, 0);
            vst1q_lane_s32(to + 8, result, 1);
            vst1q_lane_s32(to + 16, result, 2);
            vst1q_lane_s32(to + 24, result, 3);
        });
    }
    // the rows pass (lanes: four rows)
    alignas(16) s32 result[64];
    for (int group = 0; group < 2; ++group)
    {
        int32x4_t in[8];
        for (int x = 0; x < 8; ++x)
            in[x] = vld1q_s32(turned + x * 8 + group * 4);
        TransformV(in, [&](int x, int32x4_t value) { vst1q_s32(result + x * 8 + group * 4, vshrq_n_s32(vaddq_s32(value, vdupq_n_s32(0x7f)), 8)); });
    }
    // result is column major: turn it back, keeping the low byte
    for (int x = 0; x < 8; ++x)
        for (int y = 0; y < 8; ++y)
            out[y * 8 + x] = static_cast<u8>(result[x * 8 + y]);
}
#endif

// the transform of the block; store gets the row, the column and the value
template <class Store>
void InverseTransform(const s16* block, const s32* quant, Store store)
{
#if defined(__ARM_NEON)
    if (!ScalarTransform())
    {
        u8 out[64];
        InverseTransformV(block, quant, out);
        for (int y = 0; y < 8; ++y)
            for (int x = 0; x < 8; ++x)
                store(y, x, out[y * 8 + x]);
        return;
    }
#endif
    s32 columns[64];
    for (int x = 0; x < 8; ++x)
    {
        const auto value = [&](int y) { return static_cast<s32>(static_cast<u32>(quant[y * 8 + x]) * static_cast<u32>(static_cast<s32>(block[y * 8 + x]))) >> 11; };
        bool flat = true;
        for (int y = 1; y < 8; ++y)
            flat = flat && block[y * 8 + x] == 0;
        if (flat)
        {
            for (int y = 0; y < 8; ++y)
                columns[y * 8 + x] = value(0);
            continue;
        }
        const s32 in[8] = {value(0), value(1), value(2), value(3), value(4), value(5), value(6), value(7)};
        Transform(in, [&](int y, s32 result) { columns[y * 8 + x] = result; });
    }
    for (int y = 0; y < 8; ++y)
    {
        s32 in[8];
        std::memcpy(in, columns + y * 8, sizeof(in));
        Transform(in, [&](int x, s32 result) { store(y, x, static_cast<u8>((result + 0x7f) >> 8)); });
    }
}

// 82af5b88
void TransformPut(u8* dest, u32 pitch, const s16* block, const s32* quant)
{
    InverseTransform(block, quant, [=](int y, int x, u8 value) { dest[y * static_cast<size_t>(pitch) + x] = value; });
}

// 82af5eb0: every pixel four times
void TransformPutScaled(u8* dest, u32 pitch, const s16* block, const s32* quant)
{
    InverseTransform(block, quant,
        [=](int y, int x, u8 value)
        {
            u8* pixel = dest + 2 * y * static_cast<size_t>(pitch) + 2 * x;
            pixel[0] = value;
            pixel[1] = value;
            pixel[pitch] = value;
            pixel[pitch + 1] = value;
        });
}
}  // namespace

void BinkFillWords(u16* dest, u16 value, u32 count)
{
    for (; count; --count)
        *dest++ = value;
}

void BinkReadCoefficients(s16* block, BINKBITS* from)
{
    // the reader is worked on in a local copy (the list's byte writes may alias it, so the compiler stored and reloaded
    // it at every bit: the vita's movie decode was over its frame time)
    BINKBITS local = *from;
    BINKBITS* const bits = &local;
    s16 coefficients[64] = {};
    u8 list[264];
    u8* first = list + 76;
    u8* last = first + 6;
    first[0] = Entry(4, ENTRY_GROUPS);
    first[1] = Entry(24, ENTRY_GROUPS);
    first[2] = Entry(44, ENTRY_GROUPS);
    first[3] = Entry(1, ENTRY_SINGLE);
    first[4] = Entry(2, ENTRY_SINGLE);
    first[5] = Entry(3, ENTRY_SINGLE);
    for (u32 level = bits->Read(4); level; --level)
    {
        const u32 low = level - 1;
        const auto emit = [&](u32 coefficient)
        {
            const s32 value = static_cast<s32>(low ? bits->Read(low) | 1u << low : 1u);
            coefficients[coefficient] = static_cast<s16>(bits->Bit() ? -value : value);
            return true;
        };
        ReadLevel(*bits, first, last, emit);
    }
    *from = local;
    block[1] = coefficients[1];
    for (u32 pair = 1; pair < 32; ++pair)
        std::memcpy(block + pair * 2, coefficients + kPairOrder[pair], 2 * sizeof(s16));
}

void BinkIntraBlock(u8* dest, u32 pitch, const s16* block, u32 quantizer)
{
    TransformPut(dest, pitch, block, kIntraQuant[quantizer]);
}

void BinkIntraBlockScaled(u8* dest, u32 pitch, const s16* block, u32 quantizer)
{
    TransformPutScaled(dest, pitch, block, kIntraQuant[quantizer]);
}

void BinkInterBlock(u8* dest, u32 pitch, const s16* block, u32 quantizer, const u8* source, u32 sourcePitch)
{
    InverseTransform(block, kInterQuant[quantizer],
        [=](int y, int x, u8 value) { dest[y * static_cast<size_t>(pitch) + x] = static_cast<u8>(value + source[y * static_cast<size_t>(sourcePitch) + x]); });
}

void BinkReadResidue(s8* residue, BINKBITS* bits, s32 count)
{
    std::memset(residue, 0, 64);
    ReadResidue(residue, bits, count);
}

void BinkAddResidue(u8* dest, u32 pitch, const s8* residue, const u8* source, u32 sourcePitch)
{
    for (u32 pair = 0; pair < 32; ++pair)
    {
        const size_t y = pair / 4;
        const size_t x = pair % 4 * 2;
        const s8* from = residue + kPairOrder[pair];
        dest[y * pitch + x] = static_cast<u8>(source[y * sourcePitch + x] + from[0]);
        dest[y * pitch + x + 1] = static_cast<u8>(source[y * sourcePitch + x + 1] + from[1]);
    }
}
