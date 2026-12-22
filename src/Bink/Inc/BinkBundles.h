// the bundles of a plane: one kind of value for a whole row of blocks, coded together.
#pragma once

#include "BinkBlocks.h"

// one of the 16 static huffman trees and the symbols this plane gives its leaves
struct BINKTREE
{
    u8 Symbols[16];   // 0x0
    u32 Bits;         // 0x10: the longest code
    const u8* Codes;  // 0x14
};

struct BINKBUNDLE
{
    u8* Read;        // 0x0
    u8* End;         // 0x4
    u32 StartBits;   // 0x8: of the first value of a row of dcs
    u32 Signed;      // 0xc
    BINKTREE Tree;   // 0x10
    u32 CountBits;   // 0x28
    u8* Buffer;      // 0x2c

    void Open(void* buffer, u32 largest)
    {
        Buffer = static_cast<u8*>(buffer);
        CountBits = 0;
        for (u32 count = (largest + 0x1ff) & 0xffff; count; count >>= 1)
            ++CountBits;
    }
};

// the high four bits of a color: the tree depends on the ones before
struct BINKCOLORTREES
{
    BINKTREE Trees[16];  // 0x0 symbols, 0x100 bits, 0x140 codes
    u32 Last;            // 0x180
};

// 82aecc78
void BinkReadTree(BINKBITS* bits, BINKTREE* tree);
// the readers do nothing until the values of the last call are used up
// 82aed478
void BinkReadBlockTypes(BINKBUNDLE* bundle, BINKBITS* bits);
// 82aed758 / 82aed9e0: the first one for the older files, with a sign and a magnitude
void BinkReadSignedColors(BINKBUNDLE* bundle, BINKBITS* bits, BINKCOLORTREES* trees);
void BinkReadColors(BINKBUNDLE* bundle, BINKBITS* bits, BINKCOLORTREES* trees);
// 82aedc50
void BinkReadRuns(BINKBUNDLE* bundle, BINKBITS* bits);
// 82aede60
void BinkReadPatterns(BINKBUNDLE* bundle, BINKBITS* bits);
// 82aee038
void BinkReadMotion(BINKBUNDLE* bundle, BINKBITS* bits);
// 82aee2a8
void BinkReadDcs(BINKBUNDLE* bundle, BINKBITS* bits);
