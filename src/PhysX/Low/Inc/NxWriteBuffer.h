// growing or fixed memory block that debugger data is collected in.
#pragma once

#include "NxMath.h"

// writes through a 32 KB buffer when Buffered is set.
class NxBufferedWriter
{
public:
    virtual ~NxBufferedWriter() = default;
    virtual bool IsOpen() const = 0;
    bool Flush();
    u32 Store(const void* data, u32 size);
    bool StoreVec3(const NxVec3& value);
    bool StoreDword(u32 value) { return Store(&value, sizeof(value)) == sizeof(value); }

    bool Buffered = false;          // 04

protected:
    virtual int Write(const void* data, int size) = 0;

private:
    static constexpr u32 BufferSize = 0x8000;
    u32 Position = 0;               // 08
    u8 Buffer[BufferSize];          // 0c
};

class NxWriteBuffer final : public NxBufferedWriter
{
public:
    NxWriteBuffer();
    ~NxWriteBuffer() override;
    NxWriteBuffer(const NxWriteBuffer&) = delete;
    NxWriteBuffer& operator=(const NxWriteBuffer&) = delete;

    void Close();
    bool IsOpen() const override;
    u8* GetData() const { return Data; }
    int GetSize() const { return Size; }

protected:
    int Write(const void* data, int size) override;

private:
    u8* Data = nullptr;             // 800c
    int Size = 0;                   // 8010
    int Capacity = 0;               // 8014
    bool Fixed = false;             // 8018: the block is the caller's and never grows
};
