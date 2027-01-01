// package files: their tables, and names for what is in them.
#include "UnLinker.h"

#include <cstddef>

#include "UnMisc.h"

IMPLEMENT_CLASS(ULinker)     // 824124b8
IMPLEMENT_CLASS(ULinkerLoad) // 824125e0

UBOOL GIsCooking; // 82bf7a84

FArchive& operator<<(FArchive& ar, FGuid& guid) { return ar << guid.A << guid.B << guid.C << guid.D; }

static FArchive& operator<<(FArchive& ar, FCompressedChunk& chunk)
{
    return ar << chunk.UncompressedOffset << chunk.UncompressedSize << chunk.CompressedOffset << chunk.CompressedSize;
}

FArchive& operator<<(FArchive& ar, FPackageFileSummary& summary)
{
    ar << summary.Tag;
    if (summary.Tag == PACKAGE_FILE_TAG_SWAPPED) {
        // the rest is in the other byte order
        summary.Tag = PACKAGE_FILE_TAG;
        ar.ArForceByteSwapping = !ar.ArForceByteSwapping;
    }
    if (summary.Tag != PACKAGE_FILE_TAG)
        return ar;
    ar << summary.FileVersion;
    const INT version = summary.GetFileVersion();
    if (version >= 0xf9)
        ar << summary.TotalHeaderSize;
    else
        summary.TotalHeaderSize = 0;
    if (version >= 0x10d)
        ar << summary.FolderName;
    else
        summary.FolderName = TEXT("");
    ar << summary.PackageFlags << summary.NameCount << summary.NameOffset << summary.ExportCount << summary.ExportOffset
       << summary.ImportCount << summary.ImportOffset << summary.Guid;

    INT generations = summary.Generations.Num();
    ar << generations;
    if (ar.ArIsLoading) {
        summary.Generations.Empty(generations);
        for (INT i = 0; i < generations; i++)
            summary.Generations.AddItem({});
    }
    for (INT i = 0; i < generations; i++) {
        FGenerationInfo& generation = summary.Generations(i);
        ar << generation.ExportCount << generation.NameCount;
        if (version >= 0x142)
            ar << generation.NetObjectCount;
    }

    if (version >= 0xf5)
        ar << summary.EngineVersion;
    else
        summary.EngineVersion = 0;
    if (version < 0x115) {
        summary.CookedContentVersion = 0;
    } else if (GIsCooking == 1 || ar.ArIsLoading == 1) {
        ar << summary.CookedContentVersion;
    } else {
        INT none = 0;
        ar << none;
    }
    if (version >= 0x14e)
        ar << summary.CompressionFlags << summary.CompressedChunks;
    return ar;
}

FArchive& operator<<(FArchive& ar, FObjectExport& entry)
{
    ar << entry.ClassIndex << entry.SuperIndex << entry.OuterIndex << entry.ObjectName << entry.ArchetypeIndex
       << entry.ObjectFlags << entry.SerialSize;
    if (entry.SerialSize || ar.ArVer < 0xf9)
        ar << entry.SerialOffset;
    ar << entry.ComponentMap;
    if (ar.ArVer >= 0xf7)
        ar << entry.ExportFlags;
    else
        entry.ExportFlags = 0;
    if (ar.ArVer >= 0x142)
        ar << entry.GenerationNetObjectCount << entry.PackageGuid;
    return ar;
}

FArchive& operator<<(FArchive& ar, FObjectImport& entry)
{
    ar << entry.ClassPackage << entry.ClassName << entry.OuterIndex << entry.ObjectName;
    if (ar.ArIsLoading) {
        entry.SourceLinker = nullptr;
        entry.SourceIndex = -1;
        entry.Object = nullptr;
    }
    return ar;
}

ULinker::ULinker(UPackage* root, const TCHAR* filename) : LinkerRoot(root), Filename(filename), ContextFlags(0)
{
    if (GIsClient)
        ContextFlags = RF_LoadForClient;
    if (GIsServer)
        ContextFlags |= RF_LoadForServer;
}

void ULinker::StaticConstructor()
{
    Class->EmitObjectReference(OffsetIn(this, &LinkerRoot));
    const INT imports = Class->EmitStructArrayBegin(OffsetIn(this, &ImportMap), sizeof(FObjectImport));
    Class->EmitObjectReference(offsetof(FObjectImport, SourceLinker));
    Class->EmitStructArrayEnd(imports);
}

void ULinker::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    if (ar.ArIsCountingMemory) {
        ar << ImportMap << NameMap;
        ExportMap.CountBytes(ar);
    }
    ::SerializeObject(ar, LinkerRoot);
    for (INT i = 0; i < ExportMap.Num(); i++)
        ar << ExportMap(i).ObjectName;
    for (INT i = 0; i < ImportMap.Num(); i++) {
        FObjectImport& import = ImportMap(i);
        ::SerializeObject(ar, import.SourceLinker);
        ar << import.ClassPackage << import.ClassName;
    }
}

// "Outer.Object" of an import. an import can be inside an export.
FString ULinker::GetImportPathName(INT index) const
{
    FString path;
    for (INT at = -index - 1; at;) {
        const FName name = at < 0 ? ImportMap(-at - 1).ObjectName : ExportMap(at - 1).ObjectName;
        const FString inner = at == -index - 1 ? path : FString(TEXT(".")) + path;
        path = name.ToString() + inner;
        at = at < 0 ? ImportMap(-at - 1).OuterIndex : ExportMap(at - 1).OuterIndex;
    }
    return path;
}

FString ULinker::GetExportPathName(INT index) const
{
    FString path;
    for (INT at = index + 1; at; at = ExportMap(at - 1).OuterIndex) {
        const FString inner = at == index + 1 ? path : FString(TEXT(".")) + path;
        path = ExportMap(at - 1).ObjectName.ToString() + inner;
    }
    return LinkerRoot->GetPathName() + TEXT(".") + path;
}

FString ULinker::GetImportFullName(INT index) const
{
    return ImportMap(index).ClassName.ToString() + TEXT(" ") + GetImportPathName(index);
}

FString ULinker::GetExportFullName(INT index) const
{
    return GetExportClassName(index).ToString() + TEXT(" ") + GetExportPathName(index);
}

FName ULinker::GetExportClassPackage(INT index) const
{
    const INT c = ExportMap(index).ClassIndex;
    if (c < 0)
        return ImportMap(-ImportMap(-c - 1).OuterIndex - 1).ObjectName;
    return c > 0 ? LinkerRoot->GetFName() : FName(NAME_Core);
}

FName ULinker::GetExportClassName(INT index) const
{
    const INT c = ExportMap(index).ClassIndex;
    if (c < 0)
        return ImportMap(-c - 1).ObjectName;
    return c > 0 ? ExportMap(c - 1).ObjectName : FName(NAME_Class);
}
