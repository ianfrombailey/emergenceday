// blocks of compressed data.
#pragma once

#include "UnMemory.h"

constexpr DWORD COMPRESS_ZLIB = 1;
constexpr DWORD COMPRESS_LZO = 2;
constexpr DWORD COMPRESS_BiasMemory = 4; // smaller but slower
constexpr DWORD COMPRESS_BiasSpeed = 8;

// blocks hold this much before they are compressed
constexpr INT COMPRESS_BlockSize = 0x20000;

// fills all of data, or returns 0
UBOOL appUncompressMemory(DWORD flags, void* data, INT size, const void* packed, INT packedSize);
// packedSize is the room before and the used size after
UBOOL appCompressMemory(DWORD flags, void* packed, INT& packedSize, const void* data, INT size);
