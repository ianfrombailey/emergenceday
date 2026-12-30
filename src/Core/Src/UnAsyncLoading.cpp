// loads packages over many frames.
#include "PortStages.h"
#include "UnAsyncIO.h"
#include "UnLinker.h"
#include "UnMisc.h"
#include "UnPaths.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>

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

// port: what the package being read has cost so far, for the log line at its end: the waits for the disc, the making and reading
// of its objects and their post load, and the classes that took the most. only the first package is worked on, so one tally does
namespace {
struct FLoadTally {
    struct FKind {
        const UClass* Class;
        DOUBLE Seconds;
        INT Count;
    };
    FKind Kinds[128];
    INT NumKinds = 0, Ticks = 0, Objects = 0;
    DOUBLE Disc = 0., Made = 0., PostLoad = 0., Longest = 0.;
    void Add(const UObject* object, DOUBLE seconds)
    {
        if (!object)
            return;
        Objects++;
        INT k = 0;
        while (k < NumKinds && Kinds[k].Class != object->Class)
            k++;
        if (k == NumKinds && NumKinds < 128)
            Kinds[NumKinds++] = FKind{object->Class, 0., 0};
        if (k < NumKinds) {
            Kinds[k].Seconds += seconds;
            Kinds[k].Count++;
        }
    }
    void Tell(const FString& package, DOUBLE whole)
    {
        std::sort(Kinds, Kinds + NumKinds, [](const FKind& a, const FKind& b) { return a.Seconds > b.Seconds; });
        char line[600];
        int at = 0;
        for (INT k = 0; k < std::min(NumKinds, 10) && at < static_cast<int>(sizeof(line)) - 64; k++) {
            const FString name = Kinds[k].Class ? Kinds[k].Class->GetName() : FString(TEXT("none"));
            char text[40];
            int n = 0;
            for (const TCHAR* c = *name; *c && n < 39; c++)
                text[n++] = static_cast<char>(*c);
            text[n] = 0;
            at += std::snprintf(line + at, sizeof(line) - at, "%s %s %.0f ms (%d)", k ? "," : "", text, Kinds[k].Seconds * 1000., Kinds[k].Count);
        }
        char plain[64];
        int n = 0;
        for (const TCHAR* c = *package; *c && n < 63; c++)
            plain[n++] = static_cast<char>(*c);
        plain[n] = 0;
        std::fprintf(stderr, "package read in: %s, %.0f ms from first to last in %d ticks (the longest %.0f ms), %d objects: waits for the disc %.0f ms, "
                             "objects made and read %.0f ms, post load %.0f ms; most:%s\n",
                     plain, whole * 1000., Ticks, Longest * 1000., Objects, Disc * 1000., Made * 1000., PostLoad * 1000., line);
    }
};
FLoadTally GLoadTally;
}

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
    GLoadTally.Ticks++;
    GLoadTally.Longest = std::max(GLoadTally.Longest, appSeconds() - TickStartTime);
    if (finished) {
        // (the small ones stay out of the log)
        if (const DOUBLE whole = appSeconds() - LoadStartTime; GLoadTally.Disc + GLoadTally.Made + GLoadTally.PostLoad > 0.25)
            GLoadTally.Tell(PackageName, whole);
        GLoadTally = FLoadTally();
    }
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
            // port: the thread that reads the disc gets the core meanwhile, a loop that only asks again kept it from it
            const DOUBLE before = appSeconds();
            appSleep(DWORD(0));
            GLoadTally.Disc += appSeconds() - before;
            continue;
        }
        const DOUBLE before = appSeconds();
        UObject* const object = Linker->CreateExport(ExportIndex++);
        if (object)
            Linker->Preload(object);
        const DOUBLE took = appSeconds() - before;
        GLoadTally.Made += took;
        GLoadTally.Add(object, took);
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
        const DOUBLE before = appSeconds();
        object->Linker->Preload(object);
        const DOUBLE took = appSeconds() - before;
        GLoadTally.Made += took;
        GLoadTally.Add(object, took);
        Did(TEXT("preloading"), object);
    }
    return PreLoadIndex == UObject::GObjLoaded.Num();
}
UBOOL FAsyncPackage::PostLoadObjects()
{
    while (PostLoadIndex < UObject::GObjLoaded.Num() && !IsTimeLimitExceeded()) {
        UObject* const object = UObject::GObjLoaded(PostLoadIndex++);
        const DOUBLE before = appSeconds();
        object->ConditionalPostLoad();
        const DOUBLE took = appSeconds() - before;
        GLoadTally.PostLoad += took;
        GLoadTally.Add(object, took);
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

static bool bProcessingPackages;     // a package is ticked or its callbacks run
static bool bOnlyBegunPackage;       // the packages that still wait stay in the queue

// the collector keeps neither the linker nor the objects of a package that is half read, so it is finished before a collection
void UObject::FinishBegunAsyncPackage()
{
    static const bool bOff = std::getenv("EDAY_NO_FINISH_BEFORE_COLLECTION") != nullptr;
    if (bOff || bProcessingPackages || !AsyncPackages.Num() || !AsyncPackages(0).Linker)
        return;
    bOnlyBegunPackage = true;
    FlushAsyncLoading();
    bOnlyBegunPackage = false;
}

void UObject::ProcessAsyncLoading(UBOOL useTimeLimit, FLOAT timeLimit)
{
    if (!AsyncPackages.Num())
        return;
    STAGE_SCOPE("game: packages read in");
    struct FProcessing {
        bool bBefore = bProcessingPackages;
        FProcessing() { bProcessingPackages = true; }
        ~FProcessing() { bProcessingPackages = bBefore; }
    } processing;
    while (AsyncPackages.Num() && (!bOnlyBegunPackage || AsyncPackages(0).Linker) && AsyncPackages(0).Tick(useTimeLimit, timeLimit)) {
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
