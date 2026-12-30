// reads or writes the state of objects. one that does neither only visits what it is given.
#pragma once

#include <algorithm>
#include <cstring>
#include <type_traits>

#include "UnNames.h"

class FUntypedBulkData;
class ULinkerLoad;
class UObject;
struct FCompressedChunk;

// 82bfa318: the licensee version new archives start with
extern INT GPackageFileLicenseeVersion;
constexpr INT GPackageFileVersion = 0x176;
constexpr INT GEngineNetVersion = 0x917;

// base vtable 820d3788. members not named here have no reader decompiled yet.
class FArchive {
public:
    FArchive();
    virtual ~FArchive() = default;
    virtual void Serialize(void* data, INT length) {}     // 0x04
    virtual void SerializeBits(void* data, INT bits);     // 0x08
    virtual void SerializeInt(DWORD& value, DWORD max) { Serialize(&value, sizeof(value)); } // 0x0c, 821b5ae0
    virtual void Preload(UObject* object) {}              // 0x10
    virtual void CountBytes(DWORD num, DWORD max) {}      // 0x14
    virtual FArchive& operator<<(UObject*& object) { return *this; } // 0x18
    virtual FArchive& operator<<(FName& name) { return *this; }      // 0x1c
    virtual FName GetArchiveName() const;                 // 0x28, 8242ec60
    virtual ULinkerLoad* GetLinker() { return nullptr; }  // 0x2c
    virtual INT Tell() { return -1; }                     // 0x30
    virtual INT TotalSize() { return -1; }                // 0x34
    virtual UBOOL AtEnd();                                // 0x38, 821b5af8
    virtual void Seek(INT position) {}                    // 0x3c
    // data that stays in the file until it is needed
    virtual void AttachBulkData(UObject* owner, FUntypedBulkData* data) {}                // 0x40
    virtual void DetachBulkData(FUntypedBulkData* data, UBOOL ensureBulkDataIsLoaded) {}  // 0x44
    // starts reading ahead. 0 when that is not done yet.
    virtual UBOOL Precache(INT offset, INT size) { return 1; } // 0x48
    // data with its size, compressed in blocks
    void SerializeCompressed(void* data, INT length, DWORD flags); // 8242ed10
    // the parts of a compressed file. 0 when the archive cannot read those.
    virtual UBOOL SetCompressionMap(TArray<FCompressedChunk>* chunks, DWORD flags) { return 0; } // 0x4c
    virtual void Flush() {}                               // 0x50
    virtual UBOOL Close() { return !ArIsError; }          // 0x54, 821b5b68
    // port: the next bytes where they lie in memory, as read. null, with nothing read, when they are not there in one piece
    virtual const BYTE* TakeInPlace([[maybe_unused]] INT length) { return nullptr; }

    INT ArVer;              // 0x04
    INT ArNetVer;           // 0x08
    INT ArLicenseeVer;      // 0x0c
    UBOOL ArIsLoading;      // 0x10
    UBOOL ArIsSaving;       // 0x14
    UBOOL ArIsTransacting;  // 0x18
    UBOOL ArIsPersistent;   // 0x1c
    UBOOL ArForEdit;
    UBOOL ArForClient;
    UBOOL ArForServer;
    UBOOL ArIsError;        // 0x2c
    UBOOL Field30;
    UBOOL Field34;
    UBOOL Field38;
    UBOOL ArForceByteSwapping;
    INT ArSerializingDefaults;    // 0x40, counts up while defaults are serialized
    UBOOL ArIgnoreArchetypeRef;   // 0x44
    UBOOL ArIgnoreOuterRef;       // 0x48
    UBOOL ArIgnoreClassRef;       // 0x4c
    INT ArAllowEliminatingReferences; // 0x50, lowered around references that must stay
    UBOOL ArAllowLazyLoading;     // 0x54
    UBOOL ArIsObjectReferenceCollector; // 0x58, only wants objects
    UBOOL ArIsCountingMemory;
    INT Field60;
    DWORD ArPortFlags;            // 0x64
    UBOOL Field68;
};

// any object pointer
template <class T>
FArchive& SerializeObject(FArchive& ar, T*& object)
{
    UObject* base = object;
    ar << base;
    object = static_cast<T*>(base);
    return ar;
}

inline FArchive& operator<<(FArchive& ar, BYTE& value)
{
    ar.Serialize(&value, sizeof(value));
    return ar;
}
// files made for the console without a tag that tells the order are big endian
constexpr UBOOL SwapConsoleFiles = __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__;

// a number in the byte order of the file. on the console files have its own order.
template <class T>
FArchive& SerializeNumber(FArchive& ar, T& value)
{
    if (!ar.ArForceByteSwapping) {
        ar.Serialize(&value, sizeof(value));
        return ar;
    }
    BYTE* const bytes = reinterpret_cast<BYTE*>(&value);
    // turned for the file and back again
    if (!ar.ArIsLoading)
        std::reverse(bytes, bytes + sizeof(T));
    ar.Serialize(bytes, sizeof(T));
    std::reverse(bytes, bytes + sizeof(T));
    return ar;
}
// a number of the file at a place in memory
inline INT NumberAt(const FArchive& ar, const BYTE* at)
{
    DWORD value;
    std::memcpy(&value, at, sizeof(value));
    return static_cast<INT>(ar.ArForceByteSwapping ? __builtin_bswap32(value) : value);
}
inline FArchive& operator<<(FArchive& ar, WORD& value) { return SerializeNumber(ar, value); }
inline FArchive& operator<<(FArchive& ar, INT& value) { return SerializeNumber(ar, value); }
inline FArchive& operator<<(FArchive& ar, DWORD& value) { return SerializeNumber(ar, value); }
inline FArchive& operator<<(FArchive& ar, QWORD& value) { return SerializeNumber(ar, value); }
inline FArchive& operator<<(FArchive& ar, FLOAT& value) { return SerializeNumber(ar, value); }

FArchive& operator<<(FArchive& ar, FString& text); // 8232b548

// loads numbers of four bytes in one piece
inline void SerializeWords(FArchive& ar, void* data, INT count)
{
    ar.Serialize(data, count * 4);
    if (!ar.ArForceByteSwapping)
        return;
    BYTE* const bytes = static_cast<BYTE*>(data);
    for (INT i = 0; i < count; i++) {
        DWORD value;
        std::memcpy(&value, bytes + i * 4, 4);
        value = __builtin_bswap32(value);
        std::memcpy(bytes + i * 4, &value, 4);
    }
}

// goes past an array that is not needed
inline void SkipArray(FArchive& ar, INT elementSize)
{
    INT count = 0;
    ar << count;
    ar.Seek(ar.Tell() + count * elementSize);
}

template <class T>
FArchive& operator<<(FArchive& ar, TArray<T>& array)
{
    ar.CountBytes(array.ArrayNum * sizeof(T), array.ArrayMax * sizeof(T));
    INT count = array.ArrayNum;
    ar << count;
    if (ar.ArIsLoading) {
        // bytes, words and floats come in one piece
        if constexpr (std::is_same_v<T, BYTE> || std::is_same_v<T, WORD> || std::is_same_v<T, INT> || std::is_same_v<T, DWORD> || std::is_same_v<T, FLOAT>) {
            array.Empty(count);
            if (count <= 0)
                return ar;
            array.AddZeroed(count);
            if constexpr (sizeof(T) == 4) {
                SerializeWords(ar, array.GetData(), count);
            } else {
                ar.Serialize(array.GetData(), count * sizeof(T));
                if constexpr (sizeof(T) == 2)
                    for (INT i = 0; ar.ArForceByteSwapping && i < count; i++)
                        array(i) = __builtin_bswap16(array(i));
            }
            return ar;
        }
        array.Empty(count);
        for (INT i = 0; i < count; i++)
            ar << array(array.AddZeroed());
    } else {
        for (INT i = 0; i < count; i++)
            ar << array(i);
    }
    return ar;
}

// 824416d8: an array of objects of any class
template <class T>
FArchive& operator<<(FArchive& ar, TArray<T*>& array)
{
    ar.CountBytes(array.ArrayNum * sizeof(T*), array.ArrayMax * sizeof(T*));
    INT count = array.ArrayNum;
    ar << count;
    if (ar.ArIsLoading) {
        array.Empty(count);
        array.AddZeroed(count);
    }
    for (INT i = 0; i < count; i++)
        SerializeObject(ar, array(i));
    return ar;
}
