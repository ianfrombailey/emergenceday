// names objects and names for the other end of a connection.
#pragma once

#include "UnClass.h"

class UPackageMap : public UObject {
    DECLARE_CLASS(UPackageMap, UObject, UObject, 0x10000008, "Core", "Engine")

    BYTE Fields3C[0x34]; // not read yet

    void StaticConstructor(); // 82567208
    virtual UBOOL SerializeObject(FArchive& ar, UClass* c, UObject*& object) { return 1; } // 0xd4
    virtual UBOOL SupportsObject(UObject* object) { return 1; } // 0xd0
};
