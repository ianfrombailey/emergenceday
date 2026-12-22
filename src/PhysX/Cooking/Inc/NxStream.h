// the user's data stream and the byte swapping reads and writes the cooked formats use.
#pragma once

#include "NxMath.h"

class NxStream
{
public:
    virtual ~NxStream() = default;
    virtual NxU8 readByte() const = 0;
    virtual u16 readWord() const = 0;
    virtual NxU32 readDword() const = 0;
    virtual f32 readFloat() const = 0;
    virtual f64 readDouble() const = 0;
    virtual void readBuffer(void* buffer, NxU32 size) const = 0;
    virtual NxStream& storeByte(NxU8 value) = 0;
    virtual NxStream& storeWord(u16 value) = 0;
    virtual NxStream& storeDword(NxU32 value) = 0;
    virtual NxStream& storeFloat(f32 value) = 0;
    virtual NxStream& storeDouble(f64 value) = 0;
    virtual NxStream& storeBuffer(const void* buffer, NxU32 size) = 0;
};

constexpr bool NxHostIsBigEndian = __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__;

// mismatch: the data has the other byte order than the host.
u16 ReadWord(bool mismatch, const NxStream& stream);
u32 ReadDword(bool mismatch, const NxStream& stream);
f32 ReadFloat(bool mismatch, const NxStream& stream);
bool ReadFloatBuffer(f32* values, u32 count, bool mismatch, const NxStream& stream);
void ReadChunk(s8& a, s8& b, s8& c, s8& d, const NxStream& stream);
bool ReadHeader(s8 a, s8 b, s8 c, s8 d, u32& version, bool& mismatch, const NxStream& stream);
void ReadIndices(u32 maxIndex, u32 count, u32* indices, const NxStream& stream, bool mismatch);

void WriteWord(u16 value, bool mismatch, NxStream& stream);
void WriteDword(u32 value, bool mismatch, NxStream& stream);
void WriteFloat(f32 value, bool mismatch, NxStream& stream);
void WriteWordBuffer(const u16* values, u32 count, bool mismatch, NxStream& stream);
void WriteFloatBuffer(const f32* values, u32 count, bool mismatch, NxStream& stream);
bool WriteHeader(s8 a, s8 b, s8 c, s8 d, u32 version, bool mismatch, NxStream& stream);
u32 ComputeMaxIndex(const u32* indices, u32 count);
void StoreIndices(u32 maxIndex, u32 count, const u32* indices, NxStream& stream, bool mismatch);
