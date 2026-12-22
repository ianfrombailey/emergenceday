// names objects and names for the other end of a connection.
#pragma once

#include "UnClass.h"

// a package both ends know (0x3c bytes). only the member that is a reference has been read.
struct FPackageInfo {
    FName PackageName;         // 0x00
    UObject* Parent = nullptr; // 0x08
};

class UPackageMap : public UObject {
    DECLARE_CLASS(UPackageMap, UObject, UObject, 0x10000008, "Core", "Engine")

    TArray<FPackageInfo> List; // 0x3c, two maps follow at 0x48 and 0x5c

    void Serialize(FArchive& ar) override; // 82568608
    virtual UBOOL SerializeObject(FArchive& ar, UClass* c, UObject*& object) { return 1; } // 0xd4
    virtual UBOOL SupportsObject(UObject* object) { return 1; } // 0xd0
};
