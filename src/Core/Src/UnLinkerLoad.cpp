// the loader: reads the tables of a package file step by step, then makes objects from it.
#include "PortCensus.h"
#if defined(EDAY_CENSUS) && defined(__vita__)
#include <map>
#include <mutex>
#include <string>
#endif
#include <algorithm>
#include <cstring>
#include <iterator>

#include "UnAsyncIO.h"
#include "UnCompression.h"
#include "UnCompression.h"
#include "UnConfig.h"
#include "UnFile.h"
#include "UnLinker.h"
#include "UnMisc.h"
#include "UnOutputDevice.h"
#include "UnSecureHash.h"

TMap<FString, FPackagePrecacheInfo> GPackagePrecacheMap;
UBOOL GIsInitialLoad = 1; // 82bb84c8
UBOOL GIsUnattended;      // 82bf524c

// the bits of an object's flags that come from the file
constexpr QWORD RF_Load = 0x067f012500080700ull;

ULinkerLoad* ULinkerLoad::CreateLinkerAsync(UPackage* root, const TCHAR* filename, DWORD loadFlags)
{
    for (INT i = 0; i < GObjLoaders.Num(); i++)
        if (GObjLoaders(i)->LinkerRoot == root) {
            if (GObjLoaders(i))
                return GObjLoaders(i);
            break;
        }
    void* memory = StaticAllocateObject(StaticClass(), GObjTransientPkg, NAME_None, 0, nullptr, GError, nullptr, nullptr, nullptr);
    return memory ? ::new (memory) ULinkerLoad(root, filename, loadFlags) : nullptr;
}

ULinkerLoad::ULinkerLoad(UPackage* root, const TCHAR* filename, DWORD loadFlags)
    : ULinker(root, filename), LoadFlags(loadFlags | LOAD_Async), Verified(0), Loader(nullptr), NameMapIndex(0), ImportMapIndex(0),
      ExportMapIndex(0), ExportHashIndex(0), HasSerializedPackageFileSummary(0), HasFixedUpImportMap(0), HasFoundExports(0),
      HasFinishedInitialization(0), TimeLimitExceeded(0), TimeLimitCallCount(0), UseTimeLimit(0), TimeLimit(0), TickStartTime(0)
{
}

// ---- the steps

UBOOL ULinkerLoad::Tick(FLOAT timeLimit, UBOOL useTimeLimit)
{
    UBOOL done = 1;
    if (HasFinishedInitialization)
        return done;
    TimeLimit = timeLimit;
    UseTimeLimit = useTimeLimit;
    TimeLimitExceeded = 0;
    TickStartTime = appSeconds();
    do {
        done = CreateLoader() && SerializePackageFileSummary() && SerializeNameMap() && SerializeImportMap() && FixupImportMap()
            && SerializeExportMap() && CreateExportHash();
        if (done) {
            HasFoundExports = 1;
            done = !IsTimeLimitExceeded() && FinalizeCreation();
        }
    } while (!UseTimeLimit && !done);
    return done;
}

// the clock is only read once in so many calls
UBOOL ULinkerLoad::IsTimeLimitExceeded(INT granularity)
{
    TimeLimitCallCount++;
    if (!TimeLimitExceeded && UseTimeLimit && TimeLimitCallCount % granularity == 0)
        TimeLimitExceeded = appSeconds() - TickStartTime > TimeLimit;
    return TimeLimitExceeded;
}

#if defined(__vita__)
namespace {

// a file that is compressed whole, unpacked a block at a time as it is read. the console holds all of it unpacked while it is open.
class FPackedFileReader final : public FArchive {
public:
    FPackedFileReader(FArchive* file, INT size) : File(file), Size(size)
    {
        ArIsLoading = 1;
        ArIsPersistent = 1;
        // the head that FArchive::SerializeCompressed writes
        DWORD tag[2];
        INT sizes[2];
        *File << tag[0] << tag[1];
        const UBOOL wasSwapping = File->ArForceByteSwapping;
        if (tag[0] != PACKAGE_FILE_TAG)
            File->ArForceByteSwapping = !File->ArForceByteSwapping;
        *File << sizes[0] << sizes[1];
        const INT count = (Size + COMPRESS_BlockSize - 1) / COMPRESS_BlockSize;
        Blocks.AddZeroed(count);
        INT largest = 0;
        for (INT i = 0; i < count; i++) {
            *File << Blocks(i).Packed << Blocks(i).Size;
            largest = std::max(largest, Blocks(i).Packed);
        }
        File->ArForceByteSwapping = wasSwapping;
        INT place = File->Tell();
        for (INT i = 0; i < count; i++) {
            Blocks(i).Place = place;
            place += Blocks(i).Packed;
        }
        CENSUS_OWNER("blocks of files that are compressed whole");
        Packed = static_cast<BYTE*>(appMalloc(largest));
    }
    ~FPackedFileReader() override
    {
        for (FHeld& held : Held)
            appFree(held.Data);
        appFree(Packed);
        delete File;
    }
    using FArchive::operator<<;
    void Serialize(void* data, INT length) override
    {
        BYTE* to = static_cast<BYTE*>(data);
        while (length > 0) {
            const INT block = Offset / COMPRESS_BlockSize, from = Offset % COMPRESS_BlockSize;
            if (Offset >= Size) {
                std::memset(to, 0, length);
                ArIsError = 1;
                return;
            }
            if (!Now || Now->Block != block)
                Now = Find(block);
            const INT part = std::min(length, Blocks(block).Size - from);
            if (part <= 0) {
                std::memset(to, 0, length);
                ArIsError = 1;
                return;
            }
            std::memcpy(to, Now->Data + from, part);
            to += part;
            Offset += part;
            length -= part;
        }
    }
    INT Tell() override { return Offset; }
    INT TotalSize() override { return Size; }
    void Seek(INT position) override { Offset = position; }

private:
    struct FBlock {
        INT Packed, Size, Place;
    };
    struct FHeld {
        BYTE* Data = nullptr;
        INT Block = -1;
        DWORD Used = 0;
    };
    // the block, unpacked over the one that was not used for the longest time
    FHeld* Find(INT block)
    {
        FHeld* oldest = &Held[0];
        for (FHeld& held : Held) {
            if (held.Block == block) {
                held.Used = ++Clock;
                return &held;
            }
            if (held.Used < oldest->Used)
                oldest = &held;
        }
        CENSUS_OWNER("blocks of files that are compressed whole");
        if (!oldest->Data)
            oldest->Data = static_cast<BYTE*>(appMalloc(COMPRESS_BlockSize));
        File->Seek(Blocks(block).Place);
        File->Serialize(Packed, Blocks(block).Packed);
        appUncompressMemory(COMPRESS_LZO, oldest->Data, Blocks(block).Size, Packed, Blocks(block).Packed);
        oldest->Block = block;
        oldest->Used = ++Clock;
        return oldest;
    }

    FArchive* File;
    TArray<FBlock> Blocks;
    BYTE* Packed;
    FHeld Held[32];
    FHeld* Now = nullptr;
    DWORD Clock = 0;
    INT Offset = 0;
    INT Size;
};

}
#endif

UBOOL ULinkerLoad::CreateLoader()
{
    if (!Loader) {
        const auto openFailed = [this] {
            appErrorf(*Printf(*LocalizeError(TEXT("OpenFailed")), *Filename, *GFileManager->GetCurrentDirectory()));
        };
        const INT uncompressedSize = GFileManager->UncompressedFileSize(*Filename);
        if (const FPackagePrecacheInfo* precached = GPackagePrecacheMap.Find(Filename)) {
            while (*precached->PendingReads)
                appSleep(DWORD(0));
            std::atomic_thread_fence(std::memory_order_acquire);
            Loader = new FBufferReaderWithSHA(precached->PackageData, precached->PackageDataSize, 1, *Filename);
            GPackagePrecacheMap.Remove(Filename);
        } else if (uncompressedSize != -1) {
            // the whole file is compressed
#if defined(__vita__)
            Loader = new FPackedFileReader(GFileManager->CreateFileReader(*Filename), uncompressedSize);
#else
            void* data = appMalloc(uncompressedSize);
            FArchive* file = GFileManager->CreateFileReader(*Filename);
            file->SerializeCompressed(data, uncompressedSize, COMPRESS_LZO);
            delete file;
            Loader = new FBufferReader(data, uncompressedSize, 1);
#endif
        } else if (LoadFlags & LOAD_Async && !(LoadFlags & LOAD_MemoryReader)) {
            Loader = appCreateAsyncReader(*Filename);
            if (Loader->ArIsError) {
                delete Loader;
                openFailed();
            }
        } else {
            FArchive* file = GFileManager->CreateFileReader(*Filename, 0, GError);
            if (!file)
                openFailed();
            if (LoadFlags & LOAD_MemoryReader) {
                const INT size = file->TotalSize();
                void* data = appMalloc(size);
                file->Serialize(data, size);
                Loader = new FBufferReader(data, size, 1);
                delete file;
            } else {
                Loader = file;
            }
        }
        for (INT i = 0; i < GObjLoaders.Num(); i++)
            if (GObjLoaders(i)->LinkerRoot == LinkerRoot)
                appErrorf(*LocalizeError(TEXT("LinkerExists")), *LinkerRoot->GetName());
        GWarn->StatusUpdate(0, 0, *Printf(*Localize(TEXT("Progress"), TEXT("Loading")), *Filename));

        ArVer = GPackageFileVersion;
        ArLicenseeVer = GPackageFileLicenseeVersion;
        ArIsLoading = 1;
        ArIsPersistent = 1;
        ArForEdit = 0;
        ArForClient = 1;
        ArForServer = 1;
    }
    const UBOOL ready = HasSerializedPackageFileSummary || Loader->Precache(0, std::min(0x20000, Loader->TotalSize()));
    return ready && !IsTimeLimitExceeded();
}

UBOOL ULinkerLoad::SerializePackageFileSummary()
{
    if (HasSerializedPackageFileSummary)
        return !IsTimeLimitExceeded();
    static_cast<FArchive&>(*this) << Summary;
    Loader->ArVer = Summary.GetFileVersion();
    Loader->ArLicenseeVer = Summary.GetFileVersionLicensee();
    ArVer = Summary.GetFileVersion();
    ArLicenseeVer = Summary.GetFileVersionLicensee();

    // a reader that cannot read compressed parts is replaced by one that can
    if (Summary.PackageFlags & PKG_StoreCompressed && !Loader->SetCompressionMap(&Summary.CompressedChunks, Summary.CompressionFlags)) {
        const INT position = Loader->Tell();
        const UBOOL swapping = Loader->ArForceByteSwapping;
        delete Loader;
        Loader = appCreateAsyncReader(*Filename);
        Loader->Seek(position);
        Loader->ArForceByteSwapping = swapping;
        Loader->SetCompressionMap(&Summary.CompressedChunks, Summary.CompressionFlags);
    }

    UPackage* package = Cast<UPackage>(LinkerRoot);
    if (package) {
        package->PackageFlags = Summary.PackageFlags & ~PKG_Trash;
        package->FolderName = FName(*Summary.FolderName);
        if (Summary.EngineVersion > 0x993)
            package->PackageFlags |= PKG_SavedWithNewerVersion;
    }
    ArAllowLazyLoading = !(Summary.PackageFlags & PKG_DisallowLazyLoading);
    if (package && Filename.InStr(TEXT("__Trashcan")) != -1)
        package->PackageFlags |= PKG_Trash;

    if (Summary.Tag != PACKAGE_FILE_TAG)
        appErrorf(*LocalizeError(TEXT("BinaryFormat")), *Filename);
    if (Summary.GetFileVersion() < 0xe1 && !GIsUnattended
        && !GWarn->YesNo(*Printf(*Localize(TEXT("Query"), TEXT("OldVersion")), *Filename)))
        appErrorf(*LocalizeError(TEXT("OldVersionFile")), *Filename);
    if (Summary.GetFileVersion() > GPackageFileVersion || Summary.GetFileVersionLicensee() > GPackageFileLicenseeVersion)
        appErrorf(*LocalizeError(TEXT("FileVersionNewerThanEngineVersion")), *Filename);

    ImportMap.Empty(Summary.ImportCount);
    ExportMap.Empty(Summary.ExportCount);
    NameMap.Empty(Summary.NameCount);
    HasSerializedPackageFileSummary = 1;
    return !IsTimeLimitExceeded();
}

UBOOL ULinkerLoad::SerializeNameMap()
{
    if (!NameMapIndex && Summary.NameCount > 0) {
        Seek(Summary.NameOffset);
        // the header holds all tables
        if (Summary.TotalHeaderSize > 0 && !Loader->Precache(Summary.NameOffset, Summary.TotalHeaderSize - Summary.NameOffset))
            return 0;
    }
    FArchive& ar = *this;
    while (NameMapIndex < Summary.NameCount && !IsTimeLimitExceeded(100)) {
        FString text;
        QWORD flags;
        ar << text << flags;
        // names nothing in this game needs are left out. older files have the number in the text.
        FName name;
        if (flags & ContextFlags)
            name = FName(*text.Left(127), 0, FNAME_Add, ArVer < 0x15b);
        NameMap.AddItem(name);
        NameMapIndex++;
    }
    return NameMapIndex == Summary.NameCount && !IsTimeLimitExceeded();
}

UBOOL ULinkerLoad::SerializeImportMap()
{
    if (!ImportMapIndex && Summary.ImportCount > 0)
        Seek(Summary.ImportOffset);
    while (ImportMapIndex < Summary.ImportCount && !IsTimeLimitExceeded(100)) {
        FObjectImport import;
        static_cast<FArchive&>(*this) << import;
        ImportMap.AddItem(import);
        ImportMapIndex++;
    }
    return ImportMapIndex == Summary.ImportCount && !IsTimeLimitExceeded();
}

// classes that have moved or changed their name since the file was written
UBOOL ULinkerLoad::FixupImportMap()
{
    if (!HasFixedUpImportMap) {
        for (INT i = 0; i < ImportMap.Num(); i++) {
            FObjectImport& import = ImportMap(i);
            if (import.ObjectName == NAME_SoundCueLocalized && import.ClassName == NAME_Class && import.OuterIndex < 0
                && ImportMap(-import.OuterIndex - 1).ObjectName == NAME_Engine)
                import.ObjectName = NAME_SoundCue;
            if (import.ClassName == NAME_SoundCueLocalized && import.ClassPackage == NAME_Engine)
                import.ClassName = NAME_SoundCue;
            if (import.ObjectName == NAME_SequenceObjects && import.ClassName == NAME_Package)
                import.ObjectName = NAME_Engine;
            if (import.ClassPackage == NAME_SequenceObjects)
                import.ClassPackage = NAME_Engine;
            if (Loader->ArVer < 0x131 && import.ClassName == NAME_Class && import.ObjectName == FName(TEXT("TextureRenderTarget")))
                import.ObjectName = FName(TEXT("TextureRenderTarget2D"));
        }
        HasFixedUpImportMap = 1;
    }
    return !IsTimeLimitExceeded();
}

UBOOL ULinkerLoad::SerializeExportMap()
{
    if (!ExportMapIndex && Summary.ExportCount > 0)
        Seek(Summary.ExportOffset);
    while (ExportMapIndex < Summary.ExportCount && !IsTimeLimitExceeded(100)) {
        ExportMap.AddItem(FObjectExport());
        static_cast<FArchive&>(*this) << ExportMap(ExportMap.Num() - 1);
        ExportMapIndex++;
    }
    return ExportMapIndex == Summary.ExportCount && !IsTimeLimitExceeded();
}

UBOOL ULinkerLoad::CreateExportHash()
{
    if (!ExportHashIndex)
        std::fill(std::begin(ExportHash), std::end(ExportHash), -1);
    while (ExportHashIndex < ExportMap.Num() && !IsTimeLimitExceeded(100)) {
        FObjectExport& entry = ExportMap(ExportHashIndex);
        INT& head = ExportHash[HashIndex(entry.ObjectName, GetExportClassName(ExportHashIndex), GetExportClassPackage(ExportHashIndex))];
        entry.HashNext = head;
        head = ExportHashIndex;
        ExportHashIndex++;
    }
    return ExportHashIndex == ExportMap.Num() && !IsTimeLimitExceeded();
}

UBOOL ULinkerLoad::FinalizeCreation()
{
    if (!HasFinishedInitialization) {
        GObjLoaders.AddItem(this);
        if (UPackage* package = Cast<UPackage>(LinkerRoot))
            package->InitNetInfo(this);
        if (!(LoadFlags & LOAD_NoVerify))
            Verified = 1;
        HasFinishedInitialization = 1;
        // stays until its package goes
        ObjectFlags |= RF_Public;
    }
    return !IsTimeLimitExceeded();
}

// ---- imports

UBOOL ULinkerLoad::IsExportOfImport(const FObjectExport& entry, INT index, const FObjectImport& import) const
{
    const ULinkerLoad* source = import.SourceLinker;
    if (entry.ObjectName != import.ObjectName || source->GetExportClassName(index) != import.ClassName
        || source->GetExportClassPackage(index) != import.ClassPackage)
        return 0;
    if (import.OuterIndex >= 0)
        return 1;
    const FObjectImport& outer = ImportMap(-import.OuterIndex - 1);
    // without an export the outer is the package itself, which has the number 0
    return !outer.SourceLinker || entry.OuterIndex == outer.SourceIndex + 1;
}

// 1 when nothing was found and that matters
UBOOL ULinkerLoad::VerifyImportInner(INT index)
{
    FObjectImport& import = ImportMap(index);
    if ((import.SourceLinker && import.SourceIndex != -1) || import.ClassPackage == NAME_None || import.ClassName == NAME_None
        || import.ObjectName == NAME_None)
        return 0;

    UObject* package = nullptr;
    if (!import.OuterIndex) {
        UPackage* made = CreatePackage(nullptr, *import.ObjectName.ToString());
        if (made->PackageFlags & PKG_Compiling)
            return 0;
        import.SourceLinker = GetPackageLinker(made, nullptr, LOAD_Throw, nullptr, nullptr);
    } else {
        VerifyImport(-import.OuterIndex - 1);
        import.SourceLinker = ImportMap(-import.OuterIndex - 1).SourceLinker;
        if (import.SourceLinker) {
            const FObjectImport* top = &import;
            while (top->OuterIndex < 0)
                top = &ImportMap(-top->OuterIndex - 1);
            package = CreatePackage(nullptr, *top->ObjectName.ToString());
            const ULinkerLoad* source = import.SourceLinker;
            for (INT i = source->ExportHash[HashIndex(import.ObjectName, import.ClassName, import.ClassPackage)]; i != -1;
                i = source->ExportMap(i).HashNext) {
                if (!IsExportOfImport(source->ExportMap(i), i, import))
                    continue;
                if (!(source->ExportMap(i).ObjectFlags & RF_Public))
                    appErrorf(*Printf(*LocalizeError(TEXT("FailedImportPrivate")), *import.ClassName.ToString(), *GetImportFullName(index)));
                import.SourceIndex = i;
                break;
            }
        }
    }
    if (!package && LoadFlags & LOAD_FindIfFail)
        package = ANY_PACKAGE;
    if (import.SourceIndex != -1 || !package)
        return 0;

    // not in the file. it may be made by the game itself.
    UBOOL failed = 0;
    if (UObject* classPackage = StaticFindObject(UPackage::StaticClass(), nullptr, *import.ClassPackage.ToString())) {
        failed = 1;
        if (UObject* c = StaticFindObject(UClass::StaticClass(), classPackage, *import.ClassName.ToString())) {
            UObject* outer = package;
            if (import.OuterIndex < 0 && ImportMap(-import.OuterIndex - 1).Object)
                outer = ImportMap(-import.OuterIndex - 1).Object;
            UObject* object = StaticFindObject(static_cast<UClass*>(c), outer, *import.ObjectName.ToString());
            constexpr QWORD madeByGame = RF_Public | RF_Native | RF_Transient;
            if (object && (LoadFlags & LOAD_FindIfFail || (object->ObjectFlags & madeByGame) == madeByGame)) {
                import.Object = object;
                GObjImportCount++;
                failed = 0;
            }
        }
    }
    return failed;
}

void ULinkerLoad::VerifyImport(INT index)
{
    FObjectImport& import = ImportMap(index);
    const UBOOL failed = VerifyImportInner(index);
    if (!import.SourceLinker || import.SourceIndex != -1 || import.Object || !import.OuterIndex || import.ObjectName == NAME_ObjectRedirector)
        return;

    // the object may have been renamed and have left a redirector
    const FObjectImport original = import;
    import.ClassName = NAME_ObjectRedirector;
    import.ClassPackage = NAME_Core;
    VerifyImportInner(index);
    UObject* object = nullptr;
    if (import.SourceIndex != -1)
        if (UObjectRedirector* redirector = Cast<UObjectRedirector>(import.SourceLinker->CreateExport(import.SourceIndex))) {
            Preload(redirector);
            object = redirector->DestinationObject;
            if (object && object->Class->GetFName() == original.ClassName) {
                GCallbackEvent->Send(0x1f, *Filename, redirector);
                import.Object = object;
                GObjImportCount++;
            } else {
                object = nullptr;
            }
        }
    if (object) {
        import.ClassName = original.ClassName;
        import.ClassPackage = original.ClassPackage;
        import.SourceIndex = object->LinkerIndex;
        import.SourceLinker = object->Linker;
        return;
    }
    import = original;
    if (failed)
        appErrorf(*LocalizeError(TEXT("FailedImport")), *import.ClassName.ToString(), *GetImportFullName(index));
}

UObject* ULinkerLoad::IndexToObject(INT index)
{
    return index > 0 ? CreateExport(index - 1) : index < 0 ? CreateImport(-index - 1) : nullptr;
}

UObject* ULinkerLoad::CreateImport(INT index)
{
    FObjectImport& import = ImportMap(index);
    if (import.Object)
        return import.Object;

    // it is often in memory already
    const QWORD excluded = GIsAsyncLoading ? 0 : RF_AsyncLoading;
    UObject* classPackage = StaticFindObjectFast(UPackage::StaticClass(), nullptr, import.ClassPackage, 0, 0, excluded);
    UObject* c = classPackage ? StaticFindObjectFast(UClass::StaticClass(), classPackage, import.ClassName, 0, 0, excluded) : nullptr;
    if (c) {
        UObject* found;
        if (!import.OuterIndex) {
            found = CreatePackage(nullptr, *import.ObjectName.ToString());
        } else {
            UObject* outer;
            if (import.OuterIndex > 0) {
                outer = CreateExport(import.OuterIndex - 1);
            } else {
                const FObjectImport& outerImport = ImportMap(-import.OuterIndex - 1);
                if (outerImport.Object)
                    outer = outerImport.Object;
                else if (!outerImport.OuterIndex)
                    outer = CreatePackage(nullptr, *outerImport.ObjectName.ToString());
                else
                    outer = CreateImport(-import.OuterIndex - 1);
            }
            found = StaticFindObjectFast(static_cast<UClass*>(c), outer, import.ObjectName, 0, 0, excluded);
        }
        if (found) {
            import.Object = found;
            GObjImportCount++;
        }
    }
    if (import.Object || Summary.PackageFlags & PKG_RequireImportsAlreadyLoaded)
        return import.Object;

    if (!import.SourceLinker)
        VerifyImport(index);
    if (import.SourceIndex != -1) {
        import.Object = import.SourceLinker->CreateExport(import.SourceIndex);
        GObjImportCount++;
    }
    return import.Object;
}

// ---- exports

void ULinkerLoad::LoadAllObjects()
{
    for (INT i = 0; i < Summary.ExportCount; i++)
        // the flag for files read at once would wait for the first default object or class here. LOAD_Async is always set.
        if (UObject* object = CreateExport(i))
            Preload(object);
    if (LinkerRoot)
        LinkerRoot->HasBeenFullyLoaded = 1;
}

UObject* ULinkerLoad::CreateExport(INT index)
{
    FObjectExport& entry = ExportMap(index);
    if (entry.Object || !(entry.ObjectFlags & ContextFlags))
        return entry.Object;

    UClass* loadClass = static_cast<UClass*>(IndexToObject(entry.ClassIndex));
    if (!loadClass) {
        if (entry.ClassIndex)
            return nullptr;
        loadClass = UClass::StaticClass();
    }
    // only parts of classes can be made by the game itself
    if (entry.ObjectFlags & RF_Native && !loadClass->IsChildOf(UField::StaticClass()))
        entry.ObjectFlags &= ~RF_Native;
    if (!loadClass->HasAnyClassFlags(CLASS_Intrinsic))
        Preload(loadClass);
    else if (!loadClass->HasAnyClassFlags(CLASS_IsAUProperty | CLASS_IsAUState | CLASS_IsAUFunction))
        loadClass->PropagateDefaults();

    UObject* outer = nullptr;
    if (entry.OuterIndex) {
        outer = IndexToObject(entry.OuterIndex);
    } else if (entry.ExportFlags & EF_ForcedExport) {
        // a package of its own
        UPackage* package = CreatePackage(nullptr, *entry.ObjectName.ToString());
        entry.Object = package;
        package->InitNetInfo(this, index);
        GObjForcedExportCount++;
    } else {
        outer = LinkerRoot;
    }
    if (entry.Object)
        return entry.Object;
    if (!outer || entry.ArchetypeIndex == index + 1) {
        // it cannot be made, do not try again
        entry.ObjectFlags &= ~ContextFlags;
        return nullptr;
    }

    UObject* archetype = IndexToObject(entry.ArchetypeIndex);
    if (!archetype)
        archetype = loadClass->GetDefaultObject();
    Preload(archetype);

    entry.Object = StaticFindObjectFast(loadClass, outer, entry.ObjectName, 1);
    // a class of the game that has no defaults yet gets them from the file
    if (entry.Object && loadClass == UClass::StaticClass() && entry.ObjectFlags & RF_Native
        && static_cast<UClass*>(entry.Object)->NeedsDefaultProperties)
        entry.Object = nullptr;
    const auto setLinker = [this, index](UObject* object) {
        if (object->Linker)
            object->Linker->ExportMap(object->LinkerIndex).Object = nullptr;
        object->Linker = this;
        object->LinkerIndex = index;
    };
    if (entry.Object) {
        if (entry.ExportFlags & EF_ForcedExport)
            GObjForcedExportCount++;
        else
            setLinker(entry.Object);
        return entry.Object;
    }

    // what the game starts with is never collected
    const QWORD flags = (entry.ObjectFlags & RF_Load) | (GIsInitialLoad ? RF_RootSet | RF_DisregardForGC : 0) | RF_NeedLoad
        | RF_NeedPostLoadSubobjects | RF_NeedPostLoad;
    UObject* object = StaticConstructObject(loadClass, outer, entry.ObjectName, flags, archetype, GError);
    entry.Object = object;
    if (!object)
        return nullptr;
    setLinker(object);
    // (one that is in the list twice is passed over by each step. looking for it would cost more with every object of the package)
    GObjLoaded.AddItem(object);
    if (object->IsA(UStruct::StaticClass()) && entry.SuperIndex) {
        static_cast<UStruct*>(object)->SuperField = static_cast<UStruct*>(IndexToObject(entry.SuperIndex));
        GFunctionEpoch++;
    }
    if (object->IsA(UClass::StaticClass()))
        static_cast<UClass*>(object)->Bind();
    if (entry.ExportFlags & EF_ForcedExport)
        GObjForcedExportCount++;
    return entry.Object;
}

// reads an object that is only made so far. a struct needs its super first.
#if defined(EDAY_CENSUS) && defined(__vita__)
// the class' name as text that stays
static const char* GetClassText(const UClass* c)
{
    static std::mutex mutex;
    static std::map<INT, std::string> texts; // by the number of the name: a class can be collected
    const std::lock_guard<std::mutex> lock(mutex);
    std::string& text = texts[c->GetFName().Index];
    if (text.empty()) {
        const FString name = c->GetName();
        for (const TCHAR* at = *name; *at; at++)
            text += static_cast<char>(*at);
    }
    return text.c_str();
}
#endif

void ULinkerLoad::Preload(UObject* object)
{
    if (!object->HasAnyFlags(RF_NeedLoad))
        return;
    if (object->Linker != this) {
        if (object->Linker)
            object->Linker->Preload(object);
        return;
    }
    UClass* c = nullptr;
    if (object->IsA(UStruct::StaticClass())) {
        c = Cast<UClass>(object);
        if (UObject* super = static_cast<UStruct*>(object)->SuperField)
            Preload(super);
    }
    if (!object->HasAnyFlags(RF_NeedLoad))
        return;

    const FObjectExport& entry = ExportMap(object->LinkerIndex);
    CENSUS_OWNER(GetClassText(object->Class));
    const INT position = Loader->Tell();
    Loader->Seek(entry.SerialOffset);
    Loader->Precache(entry.SerialOffset, entry.SerialSize);
    object->ObjectFlags &= ~RF_NeedLoad;
    if (object->HasAnyFlags(RF_ClassDefaultObject)) {
        object->InitClassDefaultObject(object->Class);
        object->Class->SerializeDefaultObject(object, *this);
    } else {
        object->Serialize(*this);
    }
    Loader->Seek(position);

    if (object->HasAnyFlags(RF_ClassDefaultObject)) {
        object->LoadConfig();
        object->LoadLocalized();
    } else if (c && c->ClassDefaultObject && c->GetPropertiesSize()) {
        Preload(c->GetDefaultObject());
    }
}

// ---- letting go

void ULinkerLoad::DetachAllBulkData(UBOOL ensureBulkDataIsLoaded)
{
    for (INT i = 0; i < BulkDataLoaders.Num(); i++) {
        if (ensureBulkDataIsLoaded)
            BulkDataLoaders(i)->MakeSureBulkDataIsLoaded();
        BulkDataLoaders(i)->AttachedAr = nullptr;
    }
    BulkDataLoaders.Empty();
}

void ULinkerLoad::Detach(UBOOL ensureAllBulkDataIsLoaded)
{
    DetachAllBulkData(ensureAllBulkDataIsLoaded);
    for (INT i = 0; i < ExportMap.Num(); i++)
        if (UObject* object = ExportMap(i).Object) {
            if (object->Linker)
                object->Linker->ExportMap(object->LinkerIndex).Object = nullptr;
            object->Linker = nullptr;
            object->LinkerIndex = -1;
        }
    for (INT i = GObjLoaders.Num() - 1; i >= 0; i--)
        if (GObjLoaders(i) == this)
            GObjLoaders.Remove(i);
    delete Loader;
    Loader = nullptr;
    NameMap.Empty();
    ImportMap.Empty();
    ExportMap.Empty();
    LinkerRoot = nullptr;
}

void ULinkerLoad::BeginDestroy()
{
    Detach(0);
    Super::BeginDestroy();
}

// ---- as an archive

FArchive& ULinkerLoad::operator<<(UObject*& object)
{
    INT index;
    static_cast<FArchive&>(*this) << index;
    object = IndexToObject(index);
    return *this;
}

FName ULinkerLoad::NameAt(const BYTE* at) const
{
    const FName entry = NameMap(NumberAt(*this, at));
    return entry == NAME_None ? FName(NAME_None) : FName(static_cast<EName>(entry.Index), NumberAt(*this, at + 4));
}
FArchive& ULinkerLoad::operator<<(FName& name)
{
    FArchive& ar = *this;
    INT index, number = 0;
    const BYTE* const both = ArVer >= 0x157 ? Loader->TakeInPlace(8) : nullptr;
    if (both) {
        index = NumberAt(ar, both);
        number = NumberAt(ar, both + 4);
    } else {
        ar << index;
        if (ArVer >= 0x157)
            ar << number;
    }
    const FName entry = NameMap(index);
    if (entry == NAME_None)
        name = NAME_None;
    else if (ArVer < 0x157)
        name = entry;
    else if (ArVer >= 0x15b)
        name = FName(static_cast<EName>(entry.Index), number);
    else if (number && entry.Number)
        name = FName(*Printf(TEXT("%s_%d"), FName::Names(entry.Index)->Name, entry.Number - 1), number, FNAME_Add, 1);
    else
        name = FName(static_cast<EName>(entry.Index), entry.Number + number);
    return *this;
}

FName ULinkerLoad::GetArchiveName() const { return *Filename; }

void ULinkerLoad::AttachBulkData(UObject*, FUntypedBulkData* data) { BulkDataLoaders.AddItem(data); }

void ULinkerLoad::DetachBulkData(FUntypedBulkData* data, UBOOL ensureBulkDataIsLoaded)
{
    for (INT i = BulkDataLoaders.Num() - 1; i >= 0; i--)
        if (BulkDataLoaders(i) == data)
            BulkDataLoaders.Remove(i);
    if (ensureBulkDataIsLoaded)
        data->MakeSureBulkDataIsLoaded();
    data->AttachedAr = nullptr;
}

// ---- the network index

void UPackage::InitNetInfo(ULinkerLoad* linker, INT exportIndex)
{
    if (PackageFlags & PKG_ServerSideOnly)
        return;
    const auto reserve = [this](INT count) {
        while (NetObjects.Num() < count)
            NetObjects.AddItem(nullptr);
    };
    if (exportIndex == -1) {
        const FPackageFileSummary& summary = linker->Summary;
        // older files count all exports
        INT FGenerationInfo::*const count = summary.GetFileVersion() >= 0x142 ? &FGenerationInfo::NetObjectCount : &FGenerationInfo::ExportCount;
        reserve(summary.Generations(summary.Generations.Num() - 1).*count);
        GenerationNetObjectCount.Empty(summary.Generations.Num());
        for (INT i = 0; i < summary.Generations.Num(); i++)
            GenerationNetObjectCount.AddItem(summary.Generations(i).*count);
        ForcedExportBasePackageName = NAME_None;
        FileSize = linker->Loader->TotalSize();
        Guid = summary.Guid;
        return;
    }
    const FObjectExport& entry = linker->ExportMap(exportIndex);
    const TArray<INT>& counts = entry.GenerationNetObjectCount;
    if (counts.Num() <= 0) {
        PackageFlags |= PKG_ServerSideOnly;
        return;
    }
    if (!GenerationNetObjectCount.Num())
        GenerationNetObjectCount = counts;
    reserve(counts(counts.Num() - 1));
    Guid = entry.PackageGuid;
    if (linker->LinkerRoot != this)
        ForcedExportBasePackageName = linker->LinkerRoot->GetFName();
}

void appPreloadPackage(const TCHAR* name)
{
    FString file;
    GPackageFileCache->FindPackageFile(name, nullptr, file);
    FPackagePrecacheInfo& info = GPackagePrecacheMap.Set(file, FPackagePrecacheInfo{});
    std::atomic<INT>* const pending = new std::atomic<INT>(1);
    info.PendingReads = reinterpret_cast<volatile INT*>(pending);

    const INT uncompressedSize = GFileManager->UncompressedFileSize(*file);
    const INT size = GFileManager->FileSize(*file);
    constexpr INT Priority = 2;
    info.PackageDataSize = uncompressedSize != -1 ? uncompressedSize : size;
    info.PackageData = GMalloc->Malloc(info.PackageDataSize, DEFAULT_ALIGNMENT);
    if (uncompressedSize != -1)
        GetAsyncIOSystem()->LoadCompressedData(file, 0, size, uncompressedSize, info.PackageData, COMPRESS_LZO, pending, Priority);
    else
        GetAsyncIOSystem()->LoadData(file, 0, size, info.PackageData, pending, Priority);
}
