// packets of the online subsystem, always in the byte order of the network.
#pragma once

#include "UnLiveSystem.h"

template <INT Size> class TLivePacketWriter {
public:
    BYTE Data[Size];
    INT NumBytes = 0;

    void WriteByte(BYTE value) { Data[NumBytes++] = value; }
    void WriteBytes(const void* bytes, INT count)
    {
        memcpy(Data + NumBytes, bytes, count);
        NumBytes += count;
    }
    void WriteInt(DWORD value)
    {
        for (INT shift = 24; shift >= 0; shift -= 8)
            WriteByte(static_cast<BYTE>(value >> shift));
    }
    // 824b0cb0
    void WriteInt64(QWORD value)
    {
        WriteInt(static_cast<DWORD>(value >> 32));
        WriteInt(static_cast<DWORD>(value));
    }
    // 824b27b8
    void WriteId(const FUniqueNetId& id) { WriteBytes(id.Uid, sizeof(id.Uid)); }
    // the length and one byte for each character
    void WriteText(const TCHAR* text, INT length)
    {
        WriteInt(length);
        for (INT i = 0; i < length; i++)
            WriteByte(static_cast<BYTE>(text[i]));
    }
    // 824b0d40
    void WriteString(const FString& text) { WriteText(*text, text.Len()); }
    // 824b1008, 824b1288
    void WriteValue(const FSettingsData& value)
    {
        WriteByte(value.Type);
        switch (value.Type) {
        case SDT_Int32:
        case SDT_Float: WriteInt(value.Value1); break;
        case SDT_Int64:
        case SDT_Double: {
            QWORD bits;
            memcpy(&bits, value.Get64Bits(), sizeof(bits));
            WriteInt64(bits);
            break;
        }
        case SDT_String: WriteText(value.GetString(), appStrlen(value.GetString())); break;
        case SDT_Blob:
            WriteInt(value.Value1);
            WriteBytes(value.Value2, value.Value1);
            break;
        }
    }
};

class FLivePacketReader {
public:
    FLivePacketReader(const BYTE* data, INT numBytes, INT position = 0) : Data(data), NumBytes(numBytes), Position(position) {}

    // the packet comes from another machine: what it does not hold reads as zero
    BYTE ReadByte() { return Position < NumBytes ? Data[Position++] : 0; }
    void ReadBytes(void* bytes, INT count)
    {
        const INT held = std::min(count, GetLeft());
        memcpy(bytes, Data + Position, held);
        memset(static_cast<BYTE*>(bytes) + held, 0, count - held);
        Position += held;
    }
    INT GetLeft() const { return std::max(NumBytes - Position, 0); }
    // a number of things that follow, each of them at least one byte
    INT ReadCount() { return static_cast<INT>(std::min(ReadInt(), static_cast<DWORD>(GetLeft()))); }
    DWORD ReadInt()
    {
        DWORD value = 0;
        for (INT i = 0; i < 4; i++)
            value = value << 8 | ReadByte();
        return value;
    }
    QWORD ReadInt64()
    {
        const QWORD high = ReadInt();
        return high << 32 | ReadInt();
    }
    void ReadId(FUniqueNetId& id) { ReadBytes(id.Uid, sizeof(id.Uid)); } // 824b26f0
    void ReadString(FString& text);       // 824b25e0
    void ReadValue(FSettingsData& value); // 824b2328
    // 824b22a8
    void ReadProperty(FSettingsProperty& property)
    {
        property.PropertyId = ReadInt();
        ReadValue(property.Data);
    }

private:
    const BYTE* Data; // 0x0
    INT NumBytes;     // 0x4
    INT Position;     // 0x8
};

// between the values of the system and those of the script
void CopyFromLive(FSettingsData& to, const FLiveData& from); // 824a6b78
void CopyToLive(TArray<FLiveProperty>& to, const TArray<FSettingsProperty>& from); // 824abd38

FString FromAnsi(const char* text);
void ToAnsi(char* to, INT size, const TCHAR* text);
