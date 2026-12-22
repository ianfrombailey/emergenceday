// the tables of a package file. only the members used so far are named.
#pragma once

#include "UnClass.h"

// an object in the file (0x64 bytes)
struct FObjectExport {
    INT SerialOffset;   // 0x24
    UObject* Object;    // 0x28, once it is made
    // the components of the object by name, as numbers of their exports
    TMap<FName, INT> ComponentMap{NoInit}; // 0x30
    DWORD ExportFlags;  // 0x44
};

constexpr DWORD EF_ForcedExport = 1; // stored here though it belongs to an other package

// an object in an other file (0x28 bytes)
struct FObjectImport {
    UObject* Object;      // 0x1c
    ULinkerLoad* SourceLinker; // 0x20
    INT SourceIndex;           // 0x24, the export there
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

    // makes the object of an export, or returns the one there is
    UObject* CreateExport(INT index); // 82498aa0
    // gives up the objects of the file and closes it
    virtual void Detach(UBOOL ensureAllBulkDataIsLoaded); // 0xcc
};
