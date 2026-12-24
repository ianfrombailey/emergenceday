// unreal's base types. TCHAR is 16 bits in this build.
#pragma once

#include "Decomp.h"

using TCHAR = char16_t;
using UBOOL = s32;
using BITFIELD = u32;
using BYTE = u8;
using WORD = u16;
using INT = s32;
using DWORD = u32;
using QWORD = u64;
using FLOAT = f32;
using DOUBLE = f64;

constexpr INT INDEX_NONE = -1;

#define TEXT(s) u##s
