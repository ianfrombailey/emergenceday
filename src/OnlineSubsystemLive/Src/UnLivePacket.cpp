// reads packets of the online subsystem and turns the values of the system into those of the script and back.
#include "UnLivePacket.h"
#include <cstdint>

// 824b25e0
void FLivePacketReader::ReadString(FString& text)
{
    const INT length = static_cast<INT>(ReadInt());
    if (length < 1) {
        text = FString();
        return;
    }
    TArray<TCHAR> wide;
    wide.AddZeroed(length + 1);
    for (INT i = 0; i < length; i++)
        wide(i) = ReadByte();
    text = FString(wide.GetData());
}

// 824b2328
void FLivePacketReader::ReadValue(FSettingsData& value)
{
    const BYTE type = ReadByte();
    switch (type) {
    case SDT_Int32: value.SetData(static_cast<INT>(ReadInt())); break;
    case SDT_Int64: value.SetData(ReadInt64()); break;
    case SDT_String: {
        FString text;
        ReadString(text);
        value.SetData(*text);
        break;
    }
    case SDT_Double: {
        const QWORD bits = ReadInt64();
        DOUBLE number;
        memcpy(&number, &bits, sizeof(number));
        value.SetData(number);
        break;
    }
    case SDT_Float: {
        const DWORD bits = ReadInt();
        FLOAT number;
        memcpy(&number, &bits, sizeof(number));
        value.SetData(number);
        break;
    }
    case SDT_Blob: {
        const DWORD size = ReadInt();
        value.SetData(size, Data + Position);
        Position += size;
        break;
    }
    default:
        value.Empty();
        value.Type = type;
        break;
    }
}

// 824a6b78
void CopyFromLive(FSettingsData& to, const FLiveData& from)
{
    switch (from.Type) {
    case SDT_Int32: to.SetData(from.Int); break;
    case SDT_Int64: to.SetData(from.Int64); break;
    case SDT_String: to.SetData(from.String.Text); break;
    case SDT_Double: to.SetData(from.Double); break;
    case SDT_Float: to.SetData(from.Float); break;
    case SDT_Blob: to.SetData(from.Blob.Size, from.Blob.Bytes); break;
    case SDT_DateTime:
        to.Empty();
        to.Type = SDT_DateTime;
        to.Value1 = from.DateTime.High;
        to.Value2 = reinterpret_cast<void*>(static_cast<uintptr_t>(from.DateTime.Low));
        break;
    }
}

// 824abd38: text and blobs can not be searched for, they go out as empty values
void CopyToLive(TArray<FLiveProperty>& to, const TArray<FSettingsProperty>& from)
{
    to.Empty();
    to.AddZeroed(from.Num());
    for (INT i = 0; i < from.Num(); i++) {
        const FSettingsData& value = from(i).Data;
        FLiveProperty& property = to(i);
        property.Id = from(i).PropertyId;
        property.Value.Type = value.Type;
        switch (value.Type) {
        case SDT_Int32: property.Value.Int = value.GetInt(); break;
        case SDT_Int64: memcpy(&property.Value.Int64, value.Get64Bits(), sizeof(QWORD)); break;
        case SDT_Double: property.Value.Double = value.GetDouble(); break;
        case SDT_Float: property.Value.Float = value.GetFloat(); break;
        case SDT_String:
        case SDT_Blob: property.Value.Type = SDT_Empty; break;
        case SDT_DateTime:
            property.Value.DateTime.High = value.Value1;
            property.Value.DateTime.Low = static_cast<DWORD>(reinterpret_cast<uintptr_t>(value.Value2));
            break;
        }
    }
}

FString FromAnsi(const char* text)
{
    FString result;
    for (; *text; text++)
        result.AppendChar(static_cast<BYTE>(*text));
    return result;
}

void ToAnsi(char* to, INT size, const TCHAR* text)
{
    INT i = 0;
    for (; i < size - 1 && text[i]; i++)
        to[i] = static_cast<char>(text[i]);
    to[i] = 0;
}
