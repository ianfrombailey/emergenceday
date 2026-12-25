// the name table.
#include "PortCensus.h"
#include "CoreClasses.h"
#include "UnNames.h"
#include "UnOutputDevice.h"

TArray<FNameEntry*> FName::Names;
FNameEntry* FName::NameHash[4096];
UBOOL FName::Initialized;
// made by the compiler: the settings are hashed with it before the first name exists
static constexpr DWORD CRCEntry(DWORD i)
{
    DWORD crc = i << 24;
    for (INT bit = 0; bit < 8; bit++)
        crc = crc & 0x80000000 ? (crc << 1) ^ 0x04c11db7 : crc << 1;
    return crc;
}
#define CRC4(i) CRCEntry(i), CRCEntry(i + 1), CRCEntry(i + 2), CRCEntry(i + 3)
#define CRC16(i) CRC4(i), CRC4(i + 4), CRC4(i + 8), CRC4(i + 12)
#define CRC64(i) CRC16(i), CRC16(i + 16), CRC16(i + 32), CRC16(i + 48)
DWORD GCRCTable[256] = {CRC64(0), CRC64(64), CRC64(128), CRC64(192)};
#undef CRC4
#undef CRC16
#undef CRC64

// 82369e40
FNameEntry* FNameEntry::Allocate(const TCHAR* name, INT index, QWORD flags, FNameEntry* hashNext)
{
    const DWORD textSize = (appStrlen(name) + 1) * sizeof(TCHAR);
    CENSUS_OWNER("names");
    auto* entry = static_cast<FNameEntry*>(appMalloc(offsetof(FNameEntry, Name) + textSize));
    entry->Index = index;
    entry->Flags = flags;
    entry->HashNext = hashNext;
    memcpy(entry->Name, name, textSize);
    return entry;
}

FName::FName(const TCHAR* name, EFindName findType) : FName(name, 0, findType, 1) {}

// 82364678
FName::FName(const TCHAR* name, INT number, EFindName findType, UBOOL split) : FName()
{
    if (!Initialized)
        StaticInit();
    TCHAR stem[128];
    INT stemNumber;
    if (number == 0 && split == 1 && SplitNameWithNumber(name, stem, 128, stemNumber)) {
        name = stem;
        number = stemNumber + 1;
    }
    if (!*name)
        return;
    FNameEntry*& bucket = NameHash[appStrihash(name) & 4095];
    for (FNameEntry* entry = bucket; entry; entry = entry->HashNext) {
        if (appStricmp(name, entry->Name) == 0) {
            Index = entry->Index;
            Number = number;
            if (findType == FNAME_Replace)
                memcpy(entry->Name, name, (appStrlen(name) + 1) * sizeof(TCHAR));
            return;
        }
    }
    if (findType == FNAME_Find)
        return;
    Index = Names.AddZeroed();
    Number = number;
    bucket = Names(Index) = FNameEntry::Allocate(name, Index, 0, bucket);
}

// 823647f0
FString FName::ToString() const
{
    const FString text(Names(Index)->Name);
    return Number ? text + TEXT("_") + *appItoa(Number - 1) : text;
}

// 82369f00
FString FName::SafeString(INT index)
{
    if (!Initialized)
        return TEXT("Uninitialized");
    if (index < 0 || index >= Names.Num() || !Names(index))
        return TEXT("Invalid");
    return FName(static_cast<EName>(index)).ToString();
}

// 82369c70
UBOOL FName::SplitNameWithNumber(const TCHAR* name, TCHAR* newName, INT newNameLength, INT& number)
{
    const auto digit = [](TCHAR c) { return c >= '0' && c <= '9'; };
    const TCHAR* last = name + appStrlen(name) - 1;
    if (last < name || !digit(*last))
        return 0;
    const TCHAR* p = last;
    while (digit(*p) && p > name)
        p--;
    // a number that starts with zero is part of the name, unless it is zero
    if (*p != '_' || (p[1] == '0' && last - p != 1))
        return 0;
    number = appAtoi(p + 1);
    INT length = static_cast<INT>(p - name) + 1;
    if (length > newNameLength)
        length = newNameLength;
    memcpy(newName, name, (length - 1) * sizeof(TCHAR));
    newName[length - 1] = 0;
    return 1;
}

// 82364598
void FName::Hardcode(FNameEntry* entry)
{
    FNameEntry*& bucket = NameHash[appStrihash(entry->Name) & 4095];
    entry->HashNext = bucket;
    bucket = entry;
    if (Names.Num() <= entry->Index)
        Names.AddZeroed(entry->Index + 1 - Names.Num());
    Names(entry->Index) = entry;
}

// 823648e0
void FName::StaticInit()
{
    Initialized = 1;
    for (FNameEntry*& bucket : NameHash)
        bucket = nullptr;
#define NAME(number, name) Hardcode(FNameEntry::Allocate(TEXT(#name), number, 0, nullptr));
#include "UnNameTable.h"
#undef NAME
}

// 82369ae8
void FName::StaticExit()
{
    for (INT i = 0; i < Names.Num(); i++)
        if (Names(i))
            appFree(Names(i));
    Names.Empty();
    Initialized = 0;
}

// 82214098
DWORD appStrihash(const TCHAR* text)
{
    DWORD hash = 0;
    while (*text) {
        const TCHAR c = appToUpper(*text++);
        hash = (hash >> 8) ^ GCRCTable[(hash ^ c) & 255];
        hash = (hash >> 8) ^ GCRCTable[(hash ^ (c >> 8)) & 255];
    }
    return hash;
}

// 82363218
DWORD GetTypeHash(const FGuid& guid)
{
    const BYTE* const bytes = reinterpret_cast<const BYTE*>(&guid);
    DWORD crc = ~0u;
    for (size_t i = 0; i < sizeof(FGuid); i++)
        crc = (crc << 8) ^ GCRCTable[(crc >> 24) ^ bytes[i]];
    return ~crc;
}

// 8232bd48
FString appItoa(INT value)
{
    TCHAR digits[12];
    INT i = 11;
    digits[i] = 0;
    s64 rest = value < 0 ? -static_cast<s64>(value) : value;
    do {
        digits[--i] = static_cast<TCHAR>('0' + rest % 10);
        rest /= 10;
    } while (rest);
    if (value < 0)
        digits[--i] = '-';
    return digits + i;
}

// 828d0508
INT appAtoi(const TCHAR* text)
{
    while (*text == ' ' || (*text >= 9 && *text <= 13))
        text++;
    const bool negative = *text == '-';
    if (*text == '-' || *text == '+')
        text++;
    s64 value = 0;
    for (; *text >= '0' && *text <= '9'; text++) {
        value = value * 10 + *text - '0';
        if (value > 0x80000000ll)
            value = 0x80000000ll;
    }
    return static_cast<INT>(negative ? -value : value > INT32_MAX ? INT32_MAX : value);
}

void FName::DisplayHash(FOutputDevice& out)
{
    INT bins = 0, count = 0, size = 0;
    for (const FNameEntry* entry : NameHash) {
        if (entry)
            bins++;
        for (; entry; entry = entry->HashNext) {
            count++;
            size += (appStrlen(entry->Name) + 7) * 2; // as the console allocates it
        }
    }
    out.Logf(TEXT("Hash: %i names, %i/%i hash bins, Mem in bytes %i"), count, bins, 4096, size);
}
