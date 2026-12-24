// packs data in the lzo1x format. appUncompressMemory unpacks it.
#pragma once

#include "UnMemory.h"

enum ELzoSearch {
    LZO_SearchDefault, // 8255d298: remembers 32768 places
    LZO_SearchFast,    // 825581a8: remembers 512 places
};

// the most that size bytes can become
constexpr INT LzoCompressBound(INT size) { return size + size / 16 + 67; }

// packed needs room for LzoCompressBound(size) bytes. returns how many are used.
INT LzoCompress(BYTE* packed, const BYTE* data, INT size, ELzoSearch search);

// 8255cd90: the same with the best matches at every place, slow. returns 0 when size is 0x3fffffff or more.
INT LzoCompressBest(BYTE* packed, const BYTE* data, INT size);
