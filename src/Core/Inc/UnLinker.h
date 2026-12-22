// the tables of a package file. only the members used so far are named.
#pragma once

#include "UnClass.h"

// an object in the file (0x64 bytes)
struct FObjectExport {
    INT SerialOffset;   // 0x24
    UObject* Object;    // 0x28, once it is made
    DWORD ExportFlags;  // 0x44
};

// an object in an other file (0x28 bytes)
struct FObjectImport {
    UObject* Object;      // 0x1c
    ULinkerLoad* SourceLinker; // 0x20
};

class ULinker : public UObject {
    DECLARE_CLASS(ULinker, UObject, UObject, 0x10000008, "Core", "Engine")

    UPackage* LinkerRoot;                    // 0x3c
    TArray<FObjectImport> ImportMap{NoInit}; // 0xb4
    TArray<FObjectExport> ExportMap{NoInit}; // 0xc0
    void StaticConstructor();                // 82494db0
};

class ULinkerLoad : public ULinker, public FArchive {
    DECLARE_CLASS(ULinkerLoad, ULinker, UObject, 0x10000008, "Core", "Engine")

    using UObject::Serialize;
    using FArchive::Serialize;
    using UObject::operator delete;
};
