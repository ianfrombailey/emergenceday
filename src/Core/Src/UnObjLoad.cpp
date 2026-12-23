// renaming objects, and the end of loading.
#include "UnLinker.h"
#include "UnMisc.h"
#include "UnOutputDevice.h"

IMPLEMENT_CLASS(UObjectRedirector) // 822b9f50

void UObjectRedirector::StaticConstructor() { Class->EmitObjectReference(OffsetIn(this, &DestinationObject)); } // 8254a818

// 8254a850
void UObjectRedirector::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    ar << DestinationObject;
}

INT UObject::GObjBeginLoadCount;
INT UObject::GObjImportCount;
INT UObject::GObjForcedExportCount;
TArray<UObject*> UObject::GObjLoaded;
static FObjectPropagator NullPropagator;
FObjectPropagator* GObjectPropagator = &NullPropagator;

FString UObject::GetDesc() { return TEXT(""); }

// 822a7cf8
UBOOL UObject::Rename(const TCHAR* newName, UObject* newOuter, DWORD flags)
{
    if (newName) {
        UObject* existing = StaticFindObject(Class, newOuter, newName, 1);
        if (existing == this)
            return 1;
        if (existing && flags & REN_Test)
            return 0;
    }
    if (flags & REN_Test)
        return 1;
    if (!(flags & REN_ForceNoResetLoaders))
        ResetLoaders(Outer);

    const FName name = newName ? FName(newName) : MakeUniqueObjectName(newOuter ? newOuter : Outer, Class);
    GObjectPropagator->OnObjectRename(this, *name.ToString());
    UnhashObject();
    if (Outer)
        Outer->MarkPackageDirty();

    if (HasAnyFlags(RF_Public)) {
        const UBOOL moved = (newOuter && Outer != newOuter) || Name != name;
        const UBOOL isRootPackage = Class == UPackage::StaticClass() && !Outer;
        // what is stored elsewhere still finds the object by its old name
        if (moved && !isRootPackage && !GIsGame) {
            UObject* redirector = StaticConstructObject(UObjectRedirector::StaticClass(), Outer, Name, RF_Standalone | RF_Public);
            static_cast<UObjectRedirector*>(redirector)->DestinationObject = this;
        }
    }
    if (newOuter) {
        SetNetIndex(-1);
        static_cast<UPackage*>(GetOutermost())->ClearAllNetObjectsInside(this);
        newOuter->MarkPackageDirty();
        Outer = newOuter;
    }
    Name = name;
    HashObject();
    PostRename();
    return 1;
}

// 822b4d78: closes the file of a package, or every file
void UObject::ResetLoaders(UObject* outer)
{
    FlushAsyncLoading();
    const UObject* package = outer ? outer->GetOutermost() : nullptr;
    const ULinkerLoad* closing = nullptr;
    if (package)
        for (INT i = GObjLoaders.Num() - 1; i >= 0 && !closing; i--)
            if (GObjLoaders(i)->LinkerRoot == package)
                closing = GObjLoaders(i);
    for (INT i = GObjLoaders.Num() - 1; i >= 0; i--) {
        ULinkerLoad* linker = GObjLoaders(i);
        if (!package || linker->LinkerRoot == package) {
            linker->Detach(1);
            continue;
        }
        for (INT n = 0; n < linker->ImportMap.Num(); n++) {
            FObjectImport& import = linker->ImportMap(n);
            if (import.SourceLinker == closing) {
                import.SourceLinker = nullptr;
                import.SourceIndex = -1;
            }
        }
    }
}

// 822b46c0
UObject* UObject::LoadPackage(UObject* outer, const TCHAR* filename, DWORD loadFlags)
{
    constexpr DWORD LOAD_Throw = 0x8;
    constexpr DWORD LOAD_Verify = 0x10;
    if (!*filename)
        return nullptr;
    if (++GObjBeginLoadCount == 1)
        FlushAsyncLoading();
    const DOUBLE start = appSeconds();
    ULinkerLoad* const linker = GetPackageLinker(static_cast<UPackage*>(outer), filename, loadFlags | LOAD_Throw, nullptr, nullptr);
    if (!linker) {
        EndLoad();
        return nullptr;
    }
    if (!(loadFlags & LOAD_Verify))
        linker->LoadAllObjects();
    UPackage* const package = static_cast<UPackage*>(linker->LinkerRoot);
    EndLoad();
    if (package) {
        if (!GObjBeginLoadCount && !(loadFlags & LOAD_Verify))
            package->LoadTime = static_cast<FLOAT>(appSeconds() - start);
        ResetLoaders(package);
    }
    return package;
}

// 822b4968: by file, and by the place in the file
static INT CompareByLinker(const UObject* a, const UObject* b)
{
    const ULinkerLoad* first = a->Linker;
    const ULinkerLoad* second = b->Linker;
    if (!first || !second)
        return first == second ? 0 : first ? -1 : 1;
    if (first->GetFName() != second->GetFName())
        return first->GetFName().Index - second->GetFName().Index;
    return first->ExportMap(a->LinkerIndex).SerialOffset - second->ExportMap(b->LinkerIndex).SerialOffset;
}

// 822b47e8: the tables of the open files let go of the objects that may be collected
void DissociateImportsAndForcedExports()
{
    if (UObject::GObjImportCount)
        for (INT i = 0; i < UObject::GObjLoaders.Num(); i++) {
            TArray<FObjectImport>& imports = UObject::GObjLoaders(i)->ImportMap;
            for (INT n = 0; n < imports.Num(); n++)
                if (imports(n).Object && !imports(n).Object->HasAnyFlags(RF_Native)) {
                    imports(n).Object = nullptr;
                    imports(n).SourceLinker = nullptr;
                }
        }
    UObject::GObjImportCount = 0;

    if (UObject::GObjForcedExportCount)
        for (INT i = 0; i < UObject::GObjLoaders.Num(); i++) {
            TArray<FObjectExport>& exports = UObject::GObjLoaders(i)->ExportMap;
            for (INT n = 0; n < exports.Num(); n++) {
                UObject* object = exports(n).Object;
                if (!object || !(exports(n).ExportFlags & EF_ForcedExport))
                    continue;
                if (object->Linker)
                    object->Linker->ExportMap(object->LinkerIndex).Object = nullptr;
                object->Linker = nullptr;
                object->LinkerIndex = -1;
                exports(n).Object = nullptr;
            }
        }
    UObject::GObjForcedExportCount = 0;
}

// 822b4b10: the last one to end reads what was only made so far
void UObject::EndLoad()
{
    while (--GObjBeginLoadCount == 0 && (GObjLoaded.Num() || GObjImportCount || GObjForcedExportCount)) {
        // loading below may begin and end again
        GObjBeginLoadCount++;
        TArray<UObject*> loaded;
        while (GObjLoaded.Num()) {
            for (INT i = 0; i < GObjLoaded.Num(); i++)
                loaded.AddItem(GObjLoaded(i));
            GObjLoaded.Empty();
            Sort(loaded.GetData(), loaded.Num(), CompareByLinker);
            for (INT i = 0; i < loaded.Num(); i++)
                if (loaded(i)->HasAnyFlags(RF_NeedLoad))
                    loaded(i)->Linker->Preload(loaded(i));
            // reading can bring in more objects. they are read before any is finished.
            if (GObjLoaded.Num())
                continue;
            for (INT i = 0; i < loaded.Num(); i++)
                loaded(i)->ConditionalPostLoad();
            loaded.Empty(GObjLoaded.Num());
        }
        DissociateImportsAndForcedExports();
    }
}

static ULinkerLoad* FindLoader(const UPackage* package)
{
    for (INT i = 0; package && i < UObject::GObjLoaders.Num(); i++)
        if (UObject::GObjLoaders(i)->LinkerRoot == package)
            return UObject::GObjLoaders(i);
    return nullptr;
}

// the package a file is for: its name without folders and extension
static FString PackageNameOf(const TCHAR* filename)
{
    FString name(filename);
    name = name.Left(255);
    for (const TCHAR* separator : { TEXT("\\"), TEXT("/"), TEXT(":") }) {
        const INT at = name.InStr(separator, 1);
        if (at != -1)
            name = name.Mid(at + 1);
    }
    const INT dot = name.InStr(TEXT("."));
    return dot == -1 ? name : name.Left(dot);
}

ULinkerLoad* UObject::GetPackageLinker(UPackage* package, const TCHAR* filename, DWORD loadFlags, const TCHAR* language,
    const FGuid* compatibleGuid)
{
    ULinkerLoad* linker = FindLoader(package);
    if (!linker) {
        FString found;
        if (!filename) {
            if (!package)
                return nullptr;
            if (!GPackageFileCache->FindPackageFile(*package->GetName(), compatibleGuid, found)) {
                if (loadFlags & LOAD_AllowDll && package->IsA(UPackage::StaticClass()) && package->ShouldFindExportsInMemoryFirst)
                    return nullptr;
                appErrorf(*LocalizeError(TEXT("PackageNotFound")), *package->GetName());
            }
        } else {
            if (!GPackageFileCache->FindPackageFile(filename, compatibleGuid, found))
                return nullptr;
            UPackage* own = CreatePackage(nullptr, *PackageNameOf(filename));
            if (!package) {
                if (!own)
                    appErrorf(*LocalizeError(TEXT("FilenameToPackage")), filename);
                package = own;
                linker = FindLoader(package);
            } else if (package != own) {
                // the file is loaded under an other name
                ResetLoaders(package);
            }
        }
        if (!linker) {
            FString file;
            if (!GPackageFileCache->FindPackageFile(*found, nullptr, file))
                return nullptr;
            linker = ULinkerLoad::CreateLinkerAsync(package, *file, loadFlags);
            linker->Tick(0, 0);
        }
    }
    if (compatibleGuid) {
        const FGuid& guid = linker->Summary.Guid;
        if (guid.A != compatibleGuid->A || guid.B != compatibleGuid->B || guid.C != compatibleGuid->C || guid.D != compatibleGuid->D)
            appErrorf(*LocalizeError(TEXT("PackageVersion")), *package->GetName());
    }
    return linker;
}
