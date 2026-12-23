// archives that count in bits. what goes over the network is written with them, the lowest bit of a byte first.
#pragma once

#include "UnClass.h"

// count bits from one place to another, both can start inside a byte
void appBitsCpy(BYTE* dest, INT destBit, const BYTE* src, INT srcBit, INT bitCount); // 82568d20

class FBitWriter : public FArchive {
public:
    explicit FBitWriter(INT maxBits); // 82568f50
    ~FBitWriter() override = default; // 824fb408
    using FArchive::operator<<;
    void Serialize(void* data, INT length) override;     // 825690a8
    void SerializeBits(void* data, INT bits) override;   // 82568fe0
    void SerializeInt(DWORD& value, DWORD max) override; // 82569120

    // only as many bits as a value below max needs
    void WriteInt(DWORD value, DWORD max); // 825691e8
    void WriteBit(BYTE bit);               // 825692a8

    BYTE* GetData() { return &Buffer(0); }
    INT GetNumBits() const { return Num; }
    INT GetNumBytes() const { return (Num + 7) >> 3; }
    INT GetMaxBits() const { return Max; }

    TArray<BYTE> Buffer; // 0x6c
    INT Num;             // 0x78, in bits
    INT Max;             // 0x7c, in bits
};

// a place in a writer to go back to
struct FBitWriterMark {
    FBitWriterMark() = default;
    explicit FBitWriterMark(const FBitWriter& writer) : Overflowed(writer.ArIsError), Num(writer.Num) {}

    // drops all that was written since
    void Pop(FBitWriter& writer) const; // 82569308

    UBOOL Overflowed = 0; // 0x0
    INT Num = 0;          // 0x4
};

class FBitReader : public FArchive {
public:
    explicit FBitReader(const BYTE* src = nullptr, INT countBits = 0); // 825693b8
    ~FBitReader() override = default;
    using FArchive::operator<<;
    void Serialize(void* data, INT length) override { SerializeBits(data, length * 8); } // 825695a8
    void SerializeBits(void* data, INT bits) override;   // 82569450
    void SerializeInt(DWORD& value, DWORD max) override; // 82569518
    UBOOL AtEnd() override { return ArIsError || Pos == Num; } // 825695c0

    DWORD ReadInt(DWORD max)
    {
        DWORD value = 0;
        SerializeInt(value, max);
        return value;
    }
    BYTE ReadBit()
    {
        BYTE bit = 0;
        SerializeBits(&bit, 1);
        return bit;
    }
    void SetOverflowed() { ArIsError = 1; }
    INT GetBitsLeft() const { return Num - Pos; }

    TArray<BYTE> Buffer; // 0x6c
    INT Num;             // 0x78, in bits
    INT Pos = 0;         // 0x7c, in bits
};
