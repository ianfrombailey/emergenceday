#include "NxWriteBuffer.h"

#include "NxFoundation.h"

#include <cstring>

// 82905fe8
bool NxBufferedWriter::Flush()
{
    int written = 0;
    int result = 1;
    while (written < static_cast<int>(Position) && result > 0)
    {
        result = Write(Buffer + written, static_cast<int>(Position) - written);
        if (result > 0)
            written += result;
    }
    const bool complete = written == static_cast<int>(Position);
    Position = 0;
    return complete;
}

// 82906090
u32 NxBufferedWriter::Store(const void* data, u32 size)
{
    if (!Buffered)
        return static_cast<u32>(Write(data, static_cast<int>(size)));

    const u8* source = static_cast<const u8*>(data);
    u32 stored = 0;
    while (size > BufferSize - Position)
    {
        const u32 part = BufferSize - Position;
        std::memcpy(Buffer + Position, source + stored, part);
        Position = BufferSize;
        Flush();
        size -= part;
        stored += part;
    }
    if (size)
    {
        std::memcpy(Buffer + Position, source + stored, size);
        Position += size;
        stored += size;
    }
    if (Position == BufferSize)
        Flush();
    return stored;
}

// 829069d8
bool NxBufferedWriter::StoreVec3(const NxVec3& value)
{
    return Store(&value.x, 4) == 4 && Store(&value.y, 4) == 4 && Store(&value.z, 4) == 4;
}

// 82965e00
NxWriteBuffer::NxWriteBuffer()
{
    Capacity = 0x8000;
    Data = static_cast<u8*>(GNxAllocator->malloc(static_cast<size_t>(Capacity), 0x75));
}

// 82965d80
NxWriteBuffer::~NxWriteBuffer()
{
    Close();
}

// 82965920
void NxWriteBuffer::Close()
{
    if (!Fixed && Data)
        GNxAllocator->free(Data);
    Data = nullptr;
    Size = 0;
    Capacity = 0;
}

// 829659b8
bool NxWriteBuffer::IsOpen() const
{
    return Fixed ? Data && Size < Capacity : Data != nullptr;
}

// 82965a28: a fixed block takes what fits.
int NxWriteBuffer::Write(const void* data, int size)
{
    if (!Data || Capacity == 0)
        return 0;
    if (size > Capacity - Size)
    {
        if (Fixed)
        {
            size = Capacity - Size;
        }
        else
        {
            do
                Capacity *= 2;
            while (size > Capacity - Size);
            u8* old = Data;
            Data = static_cast<u8*>(GNxAllocator->malloc(static_cast<size_t>(Capacity), 0x75));
            std::memcpy(Data, old, static_cast<size_t>(Size));
            GNxAllocator->free(old);
        }
    }
    std::memcpy(Data + Size, data, static_cast<size_t>(size));
    Size += size;
    return size;
}
