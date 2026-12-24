// the 8 x 8 blocks of the video decoder: the bit reader, the coefficients and their transforms.
#pragma once

#include "Decomp.h"

// reads a stream of little endian words, the lowest bit first
struct BINKBITS
{
    u32 Bits;         // 0x0: the bits left of the current word
    const u32* Next;  // 0x4
    u32 Count;        // 0x8: how many

    u32 Read(u32 count)
    {
        u32 value;
        if (Count < count)
        {
            const u32 word = *Next++;
            value = Bits | (word << Count);
            Bits = count - Count < 32 ? word >> (count - Count) : 0;
            Count += 32 - count;
        }
        else
        {
            value = Bits;
            Bits = count < 32 ? Bits >> count : 0;
            Count -= count;
        }
        return count < 32 ? value & ((1u << count) - 1) : value;
    }

    // the next count bits, which may reach into the following word
    u32 Peek(u32 count) const
    {
        const u32 value = Count < count ? *Next << Count | Bits : Bits;
        return value & ((1u << count) - 1);
    }

    // (Read(1) without its general paths: Bits holds Count bits and nothing above them, so a new word is needed only at 0)
    bool Bit()
    {
        if (Count == 0)
        {
            Bits = *Next++;
            Count = 32;
        }
        const u32 bit = Bits & 1;
        Bits >>= 1;
        --Count;
        return bit != 0;
    }
};

// a function's own copy of the reader, given back when it ends (byte writes to the bundles may alias the caller's, so
// the compiler kept it in memory and reloaded it at every bit: the vita's movie decode was over its frame time)
struct BINKLOCALBITS
{
    BINKBITS* From;
    BINKBITS Local;
    explicit BINKLOCALBITS(BINKBITS* from) : From(from), Local(*from) {}
    ~BINKLOCALBITS() { *From = Local; }
};

// 82af5b38: count values at dest
void BinkFillWords(u16* dest, u16 value, u32 count);
// 82af65f0: the coefficients behind the first one; block gets all 64, the first one 0 is left alone
void BinkReadCoefficients(s16* block, BINKBITS* bits);
// 82af6238 / 82af6250: the transform of an intra block, the second one to twice the size
void BinkIntraBlock(u8* dest, u32 pitch, const s16* block, u32 quantizer);
void BinkIntraBlockScaled(u8* dest, u32 pitch, const s16* block, u32 quantizer);
// 82af6268: the transform of an inter block, added to the source
void BinkInterBlock(u8* dest, u32 pitch, const s16* block, u32 quantizer, const u8* source, u32 sourcePitch);
// 82af74a8 (the source block with the residue the stream holds added), in two: the two-core decode reads on one
// core and adds on the other. the residue of a block, read
void BinkReadResidue(s8* residue, BINKBITS* bits, s32 count);
// the residue added to source's block
void BinkAddResidue(u8* dest, u32 pitch, const s8* residue, const u8* source, u32 sourcePitch);
