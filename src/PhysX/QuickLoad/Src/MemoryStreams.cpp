#include "MemoryStreams.h"

#include "QuickLoadAllocator.h"

#include <cstring>

// 8293c640
MemoryWriteStream::~MemoryWriteStream()
{
    if (Data)
        GQuickLoad.Inner->free(Data);
}

// 8293c6e0
NxStream& MemoryWriteStream::storeByte(NxU8 value)
{
    return storeBuffer(&value, sizeof(value));
}

// 8293c728
NxStream& MemoryWriteStream::storeWord(u16 value)
{
    return storeBuffer(&value, sizeof(value));
}

// 8293c770
NxStream& MemoryWriteStream::storeDword(NxU32 value)
{
    return storeBuffer(&value, sizeof(value));
}

// 8293c7b8
NxStream& MemoryWriteStream::storeFloat(f32 value)
{
    return storeBuffer(&value, sizeof(value));
}

// 8293c800
NxStream& MemoryWriteStream::storeDouble(f64 value)
{
    return storeBuffer(&value, sizeof(value));
}

// 8293c848
NxStream& MemoryWriteStream::storeBuffer(const void* buffer, NxU32 size)
{
    const u32 needed = CurrentSize + size;
    if (needed > MaxSize)
    {
        MaxSize = needed + 0x1000;
        u8* grown = static_cast<u8*>(GQuickLoad.Inner->malloc(MaxSize, 0));
        if (Data)
        {
            std::memcpy(grown, Data, CurrentSize);
            GQuickLoad.Inner->free(Data);
        }
        Data = grown;
    }
    std::memcpy(Data + CurrentSize, buffer, size);
    CurrentSize += size;
    return *this;
}

template<class T>
T MemoryReadStream::Read() const
{
    T value;
    std::memcpy(&value, Position, sizeof(T));
    Position += sizeof(T);
    return value;
}

// 8293c910
NxU8 MemoryReadStream::readByte() const { return Read<u8>(); }
// 8293c928
u16 MemoryReadStream::readWord() const { return Read<u16>(); }
// 8293c940
NxU32 MemoryReadStream::readDword() const { return Read<u32>(); }
// 8293c958
f32 MemoryReadStream::readFloat() const { return Read<f32>(); }
// 8293c978
f64 MemoryReadStream::readDouble() const { return Read<f64>(); }

// 8293c998
void MemoryReadStream::readBuffer(void* buffer, NxU32 size) const
{
    std::memcpy(buffer, Position, size);
    Position += size;
}
