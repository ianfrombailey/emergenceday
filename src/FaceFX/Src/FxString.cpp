#include "FxString.h"

#include <cstring>

namespace OC3Ent {
namespace Face {

FxString::FxString(u32 size) : Data(size ? static_cast<char*>(FxAlloc(size)) : nullptr), Allocated(size), Length(0)
{
}

void FxString::Swap(FxString& other)
{
    char* data = Data;
    Data = other.Data;
    other.Data = data;
    u32 allocated = Allocated;
    Allocated = other.Allocated;
    other.Allocated = allocated;
    Length = other.Length;
}

FxString::FxString(const char* str, s32 length) : Data(nullptr), Allocated(0), Length(0)
{
    if (!str)
        return;
    u32 count = length == -1 ? static_cast<u32>(std::strlen(str)) : static_cast<u32>(length);
    if (!count)
        return;
    FxString copy(count + 1);
    std::memcpy(copy.Data, str, count);
    copy.Length = count;
    Swap(copy);
    Data[Length] = 0;
}

FxString::FxString(const FxString& other) : FxString(other.Length ? other.Length + 1 : 0)
{
    std::memcpy(Data, other.Data, other.Length);
    Length = other.Length;
    if (Length)
        Data[Length] = 0;
}

FxString& FxString::operator=(const FxString& other)
{
    FxString copy(other);
    Swap(copy);
    return *this;
}

const char* FxString::GetData() const
{
    if (!Data) {
        char* data = static_cast<char*>(FxAlloc(0x10));
        FxFree(Data, Allocated);
        Data = data;
        Allocated = 0x10;
        Length = 0;
    }
    Data[Length] = 0;
    return Data;
}

bool FxString::operator==(const FxString& other) const
{
    u32 length = Length;
    if (length != other.Length)
        return false;
    const u8* b = reinterpret_cast<const u8*>(other.GetData());
    const u8* a = reinterpret_cast<const u8*>(GetData());
    s32 difference = 0;
    for (const u8* end = a + length; a != end; a++, b++) {
        difference = *a - *b;
        if (difference)
            break;
    }
    return difference == 0;
}

bool FxString::operator==(const char* str) const
{
    if (!str)
        return false;
    u32 length = Length;
    if (length != std::strlen(str))
        return false;
    const u8* a = reinterpret_cast<const u8*>(GetData());
    const u8* b = reinterpret_cast<const u8*>(str);
    s32 difference = 0;
    for (const u8* end = a + length; a != end; a++, b++) {
        difference = *a - *b;
        if (difference)
            break;
    }
    return difference == 0;
}

} // namespace Face
} // namespace OC3Ent
