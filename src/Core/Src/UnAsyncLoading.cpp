// loads packages over many frames.
#include "PortStages.h"
#include "UnAsyncIO.h"
#include "UnLinker.h"
#include "UnMisc.h"
#include "UnPaths.h"

void DissociateImportsAndForcedExports(); // UnObjLoad.cpp

// a package on its way (0x58 bytes)
struct FAsyncPackage {
    struct FCallback {
        UObject::FAsyncCompletionCallback Function;
        void* Argument;
    };

    FString PackageName;           // 0x04
    ULinkerLoad* Linker = nullptr; // 0x10
    TArray<FCallback> Callbacks;   // 0x14
    INT ImportIndex = 0;           // 0x20
    INT ExportIndex = 0;           // 0x24
    INT PreLoadIndex = 0;          // 0x28
    INT PostLoadIndex = 0;         // 0x2c
    FLOAT TimeLimit = 0.f;         // 0x30
    UBOOL bUseTimeLimit = 0;       // 0x34
    UBOOL bTimeLimitExceeded = 0;  // 0x38
    DOUBLE TickStartTime = 0.0;    // 0x3c
    // what was worked on last, for the debugger
    UObject* LastObject = nullptr;        // 0x44
    const TCHAR* LastTypeOfWork = nullptr; // 0x48
    DOUBLE LoadStartTime = 0.0;    // 0x4c
    FLOAT LoadPercentage = 0.f;    // 0x54

    UBOOL Tick(UBOOL useTimeLimit, FLOAT timeLimit); // 8242a510, 1 when it is loaded

private:
    UBOOL IsTimeLimitExceeded(); // 8242a478
    UBOOL CreateLinker();        // 8242a830
    UBOOL FinishLinker();
    UBOOL CreateImports();
    UBOOL CreateExports();       // 8242a920
    UBOOL PreLoadObjects();
    UBOOL PostLoadObjects();
    UBOOL FinishObjects();       // 8242aa80
    void Did(const TCHAR* work, UObject* object)
    {
        LastTypeOfWork = work;
        LastObject = object;
    }
};
static TArray<FAsyncPackage> AsyncPackages; // 82bfc5d4, the first one is worked on

UBOOL FAsyncPackage::IsTimeLimitExceeded()
{
    if (!bTimeLimitExceeded && bUseTimeLimit)
        bTimeLimitExceeded = appSeconds() - TickStartTime > TimeLimit;
    return bTimeLimitExceeded;
}

UBOOL FAsyncPackage::Tick(UBOOL useTimeLimit, FLOAT timeLimit)
{
    TimeLimit = timeLimit;
    bUseTimeLimit = useTimeLimit;
    bTimeLimitExceeded = 0;
    TickStartTime = appSeconds();
    if (LoadStartTime == 0.0)
        LoadStartTime = TickStartTime;

    UBOOL finished;
    do {
        UObject::GObjBeginLoadCount++;
        GIsAsyncLoading = 1;
        finished = CreateLinker() && FinishLinker() && CreateImports() && CreateExports() && PreLoadObjects() && PostLoadObjects();
        GIsAsyncLoading = 0;
        UObject::GObjBeginLoadCount--;
        if (finished)
            finished = FinishObjects();
    } while (!IsTimeLimitExceeded() && !finished);
    Did(nullptr, nullptr);
    return finished;
}

UBOOL FAsyncPackage::CreateLinker()
{
    if (!Linker) {
        Did(TEXT("creating Linker"), nullptr);
        UPackage* const package = UObject::CreatePackage(nullptr, *PackageName);
        FString file;
        GPackageFileCache->FindPackageFile(*PackageName, nullptr, file);
        Linker = ULinkerLoad::CreateLinkerAsync(package, *file, GIsGame ? LOAD_Async | LOAD_NoVerify : 0);
    }
    return 1;
}
UBOOL FAsyncPackage::FinishLinker()
{
    if (Linker->IsInitialized())
        return 1;
    Did(TEXT("ticking linker"), Linker->LinkerRoot);
    if (Linker->Tick(TimeLimit, bUseTimeLimit))
        return 1;
    // it only stops when the time is over or the file is not there yet
    bTimeLimitExceeded = bUseTimeLimit;
    return 0;
}
UBOOL FAsyncPackage::CreateImports()
{
    while (ImportIndex < Linker->ImportMap.Num() && !IsTimeLimitExceeded()) {
        UObject* const object = Linker->CreateImport(ImportIndex++);
        Did(TEXT("creating imports for"), object);
    }
    return ImportIndex == Linker->ImportMap.Num();
}
UBOOL FAsyncPackage::CreateExports()
{
    while (ExportIndex < Linker->ExportMap.Num() && !IsTimeLimitExceeded()) {
        const FObjectExport& entry = Linker->ExportMap(ExportIndex);
        if (!Linker->Precache(entry.SerialOffset, entry.SerialSize)) {
            // nothing else to do until the data is there
            bTimeLimitExceeded = bUseTimeLimit;
            if (bUseTimeLimit)
                return 0;
            continue;
        }
        UObject* const object = Linker->CreateExport(ExportIndex++);
        if (object)
            Linker->Preload(object);
        Did(TEXT("creating exports for"), object);
        LoadPercentage = 100.f * ExportIndex / Linker->ExportMap.Num();
    }
    return ExportIndex == Linker->ExportMap.Num();
}
// both can add objects to the list
UBOOL FAsyncPackage::PreLoadObjects()
{
    while (PreLoadIndex < UObject::GObjLoaded.Num() && !IsTimeLimitExceeded()) {
        UObject* const object = UObject::GObjLoaded(PreLoadIndex++);
        object->Linker->Preload(object);
        Did(TEXT("preloading"), object);
    }
    return PreLoadIndex == UObject::GObjLoaded.Num();
}
UBOOL FAsyncPackage::PostLoadObjects()
{
    while (PostLoadIndex < UObject::GObjLoaded.Num() && !IsTimeLimitExceeded()) {
        UObject* const object = UObject::GObjLoaded(PostLoadIndex++);
        object->ConditionalPostLoad();
        Did(TEXT("postloading"), object);
    }
    return PreLoadIndex == UObject::GObjLoaded.Num() && PostLoadIndex == UObject::GObjLoaded.Num();
}
UBOOL FAsyncPackage::FinishObjects()
{
    Did(TEXT("finishing all objects"), nullptr);
    // from now on they are found
    TArray<UObject*>& made = UObject::GObjConstructedDuringAsyncLoading;
    for (INT i = 0; i < made.Num(); i++)
        made(i)->ObjectFlags &= ~RF_AsyncLoading;
    made.Empty();
    UObject::GObjLoaded.Empty();
    DissociateImportsAndForcedExports();

    UPackage* const package = Linker->LinkerRoot;
    if (package) {
        package->HasBeenFullyLoaded = 1;
        package->LoadTime = static_cast<FLOAT>(appSeconds() - LoadStartTime);
    }
    return 1;
}

static INT FindAsyncPackage(const TCHAR* name)
{
    for (INT i = 0; i < AsyncPackages.Num(); i++)
        if (!appStricmp(*AsyncPackages(i).PackageName, name))
            return i;
    return -1;
}
void UObject::LoadPackageAsync(const FString& packageName, FAsyncCompletionCallback callback, void* argument)
{
    const FString name = BaseNameOf(packageName);
    INT index = FindAsyncPackage(*name);
    if (index == -1) {
        FAsyncPackage package;
        package.PackageName = name;
        index = AsyncPackages.AddItem(package);
    }
    if (callback)
        AsyncPackages(index).Callbacks.AddItem({ callback, argument });
}
FLOAT UObject::GetAsyncLoadPercentage(const FString& packageName)
{
    const INT index = FindAsyncPackage(*packageName);
    return index == -1 ? -1.f : AsyncPackages(index).LoadPercentage;
}
UBOOL UObject::IsAsyncLoading() { return AsyncPackages.Num() != 0; }

void UObject::ProcessAsyncLoading(UBOOL useTimeLimit, FLOAT timeLimit)
{
    if (!AsyncPackages.Num())
        return;
    STAGE_SCOPE("game: packages read in");
    while (AsyncPackages.Num() && AsyncPackages(0).Tick(useTimeLimit, timeLimit)) {
        // a callback can ask for more packages and move the array
        const TArray<FAsyncPackage::FCallback> callbacks = AsyncPackages(0).Callbacks;
        UPackage* const root = AsyncPackages(0).Linker->LinkerRoot;
        for (INT i = 0; i < callbacks.Num(); i++)
            callbacks(i).Function(root, callbacks(i).Argument);
        // the file is not needed any more
        FAsyncPackage& package = AsyncPackages(0);
        if (package.Linker) {
            package.Linker->Detach(0);
            package.Linker = nullptr;
        }
        AsyncPackages.Remove(0);
    }
}
void UObject::FlushAsyncLoading()
{
    if (!AsyncPackages.Num())
        return;
    // only what the packages wait for is read meanwhile
    GetAsyncIOSystem()->SetMinPriority(AIOP_BelowNormal);
    ProcessAsyncLoading(0, 0.f);
    GetAsyncIOSystem()->SetMinPriority(AIOP_MIN);
}
