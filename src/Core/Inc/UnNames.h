// names: numbers of entries in a global table of strings, compared without case.
#pragma once

#include "UnTemplate.h"

// the names the engine knows by number
enum EName : INT {
#define NAME(number, name) NAME_##name = number,
#include "UnNameTable.h"
#undef NAME
};

enum EFindName {
    FNAME_Find,    // gives None when the name does not exist
    FNAME_Add,     // makes the name when it does not exist
    FNAME_Replace, // takes over the case of the text
};

// lines of a suppressed log are not written
constexpr QWORD RF_Suppress = 0x0000100000000000;

struct FNameEntry {
    INT Index;
    QWORD Flags;
    FNameEntry* HashNext;
    TCHAR Name[1]; // as long as the name

    static FNameEntry* Allocate(const TCHAR* name, INT index, QWORD flags, FNameEntry* hashNext);
};

struct FName {
    INT Index;
    INT Number; // one more than the number after the underscore, or 0 without one

    FName() : Index(NAME_None), Number(0) {}
    FName(ENoInit) {}
    FName(EName name, INT number = 0) : Index(name), Number(number) {}
    FName(const TCHAR* name, EFindName findType = FNAME_Add);
    // splits a number like the 5 of Name_5 off when split is set and number is 0
    FName(const TCHAR* name, INT number, EFindName findType, UBOOL split);

    bool operator==(const FName& other) const { return Index == other.Index && Number == other.Number; }
    bool operator!=(const FName& other) const { return !(*this == other); }
    FString ToString() const;

    static void StaticInit();
    static void StaticExit();
    // how full the table of names is
    static void DisplayHash(class FOutputDevice& out); // 82369bd8
    // the text of a name by index, for messages
    static FString SafeString(INT index);
    static UBOOL SplitNameWithNumber(const TCHAR* name, TCHAR* newName, INT newNameLength, INT& number);

    static TArray<FNameEntry*> Names;        // 82c0c8cc
    static FNameEntry* NameHash[4096];       // 82be85e8
    static UBOOL Initialized;                // 82c0e8f0

private:
    static void Hardcode(FNameEntry* entry);
};

// 82be81e8: checksums of one byte
extern DWORD GCRCTable[256];
// a checksum of the text without its case
DWORD appStrihash(const TCHAR* text);
FString appItoa(INT value);
INT appAtoi(const TCHAR* text);
