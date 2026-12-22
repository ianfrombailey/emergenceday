// base types and the markers for code that is not decompiled or not ported yet.
#pragma once

#include <cstddef>
#include <cstdint>

using s8 = int8_t;
using u8 = uint8_t;
using s16 = int16_t;
using u16 = uint16_t;
using s32 = int32_t;
using u32 = uint32_t;
using s64 = int64_t;
using u64 = uint64_t;
using f32 = float;
using f64 = double;

// a big-endian word of game data, at any alignment.
inline u32 LoadBigU32(const void* data)
{
    const u8* bytes = static_cast<const u8*>(data);
    return static_cast<u32>(bytes[0]) << 24 | static_cast<u32>(bytes[1]) << 16 | static_cast<u32>(bytes[2]) << 8 | bytes[3];
}

// logs a function that has not been decompiled yet and aborts.
[[noreturn]] void NotDecompiled(u32 address, const char* function);
// logs an xdk call that has no host version yet and aborts.
[[noreturn]] void NotPorted(u32 address, const char* function);

// marks code that has not been decompiled yet. never leave one on a path that runs.
#define NOT_DECOMPILED(address) ::NotDecompiled(address, __func__)
// marks an xdk call the host does not implement yet. the address is the xdk function in default.xex.
#define NOT_PORTED(address) ::NotPorted(address, __func__)
