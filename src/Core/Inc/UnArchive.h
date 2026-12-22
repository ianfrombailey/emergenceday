// reads or writes the state of objects. one that does neither only visits what it is given.
#pragma once

#include "UnNames.h"

class UObject;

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
    virtual FString GetArchiveName() const;               // 0x28, 8242ec60
    virtual INT Tell() { return -1; }                     // 0x30
    virtual INT TotalSize() { return -1; }                // 0x34
    virtual UBOOL AtEnd();                                // 0x38, 821b5af8
    virtual void Seek(INT position) {}                    // 0x3c
    // starts reading ahead. 0 when that is not done yet.
    virtual UBOOL Precache(INT offset, INT size) { return 1; } // 0x48
    virtual void Flush() {}                               // 0x50
    virtual UBOOL Close() { return !ArIsError; }          // 0x54, 821b5b68

    INT ArVer;              // 0x04
    INT ArNetVer;           // 0x08
    INT ArLicenseeVer;      // 0x0c
    UBOOL ArIsLoading;      // 0x10
    UBOOL ArIsSaving;       // 0x14
    UBOOL ArIsTransacting;  // 0x18
    UBOOL ArIsPersistent;   // 0x1c
    UBOOL Field20;
    UBOOL Field24;
    UBOOL Field28;
    UBOOL ArIsError;        // 0x2c
    UBOOL Field30;
    UBOOL Field34;
    UBOOL Field38;
    UBOOL Field3C;
    INT ArSerializingDefaults;    // 0x40, counts up while defaults are serialized
    UBOOL ArIgnoreArchetypeRef;   // 0x44
    UBOOL ArIgnoreOuterRef;       // 0x48
    UBOOL ArIgnoreClassRef;       // 0x4c
    INT ArAllowEliminatingReferences; // 0x50, lowered around references that must stay
    UBOOL Field54;
    UBOOL ArIsObjectReferenceCollector; // 0x58, only wants objects
    UBOOL Field5C;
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
inline FArchive& operator<<(FArchive& ar, WORD& value)
{
    ar.Serialize(&value, sizeof(value));
    return ar;
}
inline FArchive& operator<<(FArchive& ar, INT& value)
{
    ar.Serialize(&value, sizeof(value));
    return ar;
}
inline FArchive& operator<<(FArchive& ar, DWORD& value)
{
    ar.Serialize(&value, sizeof(value));
    return ar;
}
inline FArchive& operator<<(FArchive& ar, QWORD& value)
{
    ar.Serialize(&value, sizeof(value));
    return ar;
}

FArchive& operator<<(FArchive& ar, FString& text); // 8232b548

template <class T>
FArchive& operator<<(FArchive& ar, TArray<T>& array)
{
    ar.CountBytes(array.ArrayNum * sizeof(T), array.ArrayMax * sizeof(T));
    INT count = array.ArrayNum;
    ar << count;
    if (ar.ArIsLoading) {
        array.Empty(count);
        for (INT i = 0; i < count; i++)
            ar << array(array.AddZeroed());
    } else {
        for (INT i = 0; i < count; i++)
            ar << array(i);
    }
    return ar;
}
