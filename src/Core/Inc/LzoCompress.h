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

// where a packer is, for a program that shows it
struct LzoProgress {
    enum EState { Reading = -1, Start = 1, End = 2, Block = 3, Done = 4 };
    void (*Report)(const LzoProgress& progress, DWORD bytesRead, DWORD bytesWritten, INT state) = nullptr; // 0x08
    void (*UserReport)(DWORD bytesRead, DWORD bytesWritten) = nullptr;                                    // 0x00 of the user's part
};

// 8255cd90: the same with the best matches at every place, slow. returns 0 when size is 0x3fffffff or more.
INT LzoCompressBest(BYTE* packed, const BYTE* data, INT size, void (*report)(DWORD bytesRead, DWORD bytesWritten) = nullptr);
