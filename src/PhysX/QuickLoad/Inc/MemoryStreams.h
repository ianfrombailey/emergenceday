// streams over a block of memory.
#pragma once

#include "NxStream.h"

// 8205a464: grows as it is written.
class MemoryWriteStream final : public NxStream
{
public:
    MemoryWriteStream() = default;
    MemoryWriteStream(const MemoryWriteStream&) = delete;
    MemoryWriteStream& operator=(const MemoryWriteStream&) = delete;
    ~MemoryWriteStream() override;

    NxU8 readByte() const override { return 0; }
    u16 readWord() const override { return 0; }
    NxU32 readDword() const override { return 0; }
    f32 readFloat() const override { return 0.0f; }
    f64 readDouble() const override { return 0.0; }
    void readBuffer(void* buffer, NxU32 size) const override {}
    NxStream& storeByte(NxU8 value) override;
    NxStream& storeWord(u16 value) override;
    NxStream& storeDword(NxU32 value) override;
    NxStream& storeFloat(f32 value) override;
    NxStream& storeDouble(f64 value) override;
    NxStream& storeBuffer(const void* buffer, NxU32 size) override;

    u32 CurrentSize = 0;                // 04
    u32 MaxSize = 0;                    // 08
    u8* Data = nullptr;                 // 0c
};

// 8205a4d0
class MemoryReadStream final : public NxStream
{
public:
    explicit MemoryReadStream(const u8* data) : Position(data) {}

    NxU8 readByte() const override;
    u16 readWord() const override;
    NxU32 readDword() const override;
    f32 readFloat() const override;
    f64 readDouble() const override;
    void readBuffer(void* buffer, NxU32 size) const override;
    NxStream& storeByte(NxU8 value) override { return *this; }
    NxStream& storeWord(u16 value) override { return *this; }
    NxStream& storeDword(NxU32 value) override { return *this; }
    NxStream& storeFloat(f32 value) override { return *this; }
    NxStream& storeDouble(f64 value) override { return *this; }
    NxStream& storeBuffer(const void* buffer, NxU32 size) override { return *this; }

private:
    template<class T> T Read() const;

    mutable const u8* Position;         // 04
};
