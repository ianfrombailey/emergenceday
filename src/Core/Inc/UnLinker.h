// package files: their tables, and the loader that makes objects from them.
#pragma once

#include "UnClass.h"
#include "UnBulkData.h"

constexpr DWORD PACKAGE_FILE_TAG = 0x9e2a83c1;
constexpr DWORD PACKAGE_FILE_TAG_SWAPPED = 0xc1832a9e;

// for GetPackageLinker and its friends
constexpr DWORD LOAD_Async = 0x0001;
constexpr DWORD LOAD_Throw = 0x0008;
constexpr DWORD LOAD_AllowDll = 0x0020;      // no error for a package that only exists in memory
constexpr DWORD LOAD_NoVerify = 0x0080;
constexpr DWORD LOAD_FindIfFail = 0x4000;    // takes an object from memory when the file does not have it
constexpr DWORD LOAD_MemoryReader = 0x8000;  // reads the whole file at once

// package flags
constexpr DWORD PKG_SavedWithNewerVersion = 0x20;
constexpr DWORD PKG_Compiling = 0x10000;
constexpr DWORD PKG_Trash = 0x40000;
constexpr DWORD PKG_DisallowLazyLoading = 0x80000;
constexpr DWORD PKG_RequireImportsAlreadyLoaded = 0x800000;
constexpr DWORD PKG_StoreCompressed = 0x2000000;

struct FGenerationInfo {
    INT ExportCount;
    INT NameCount;
    INT NetObjectCount;
};

// a part of the file that is compressed on its own
struct FCompressedChunk {
    INT UncompressedOffset;
    INT UncompressedSize;
    INT CompressedOffset;
    INT CompressedSize;
};

// the start of a package file (0x68 bytes)
struct FPackageFileSummary {
    DWORD Tag = 0;             // 0x00
    DWORD FileVersion = 0;     // 0x04, the version of the licensee in the high half
    INT TotalHeaderSize = 0;   // 0x08
    DWORD PackageFlags = 0;    // 0x0c
    FString FolderName;        // 0x10
    INT NameCount = 0, NameOffset = 0;     // 0x1c
    INT ExportCount = 0, ExportOffset = 0; // 0x24
    INT ImportCount = 0, ImportOffset = 0; // 0x2c
    FGuid Guid{};                          // 0x34
    TArray<FGenerationInfo> Generations;   // 0x44
    INT EngineVersion = 0;                 // 0x50
    INT CookedContentVersion = 0;          // 0x54
    DWORD CompressionFlags = 0;            // 0x58
    TArray<FCompressedChunk> CompressedChunks; // 0x5c

    INT GetFileVersion() const { return FileVersion & 0xffff; }
    INT GetFileVersionLicensee() const { return FileVersion >> 16; }
};
FArchive& operator<<(FArchive& ar, FPackageFileSummary& summary); // 82494930
FArchive& operator<<(FArchive& ar, FGuid& guid);                  // 82456d80

// in the numbers of the tables: above 0 an export, below 0 an import, 0 nothing

// an object in the file (0x64 bytes)
struct FObjectExport {
    FName ObjectName;                        // 0x00
    INT OuterIndex = 0;                      // 0x08
    INT ClassIndex = 0;                      // 0x0c, 0 for a class
    INT SuperIndex = 0;                      // 0x10
    INT ArchetypeIndex = 0;                  // 0x14
    QWORD ObjectFlags = 0;                   // 0x18
    INT SerialSize = 0;                      // 0x20
    INT SerialOffset = 0;                    // 0x24
    UObject* Object = nullptr;               // 0x28, once it is made
    INT HashNext = -1;                       // 0x2c
    // the components of the object by name, as numbers of their exports
    TMap<FName, INT> ComponentMap;           // 0x30
    DWORD ExportFlags = 0;                   // 0x44
    TArray<INT> GenerationNetObjectCount;    // 0x48, of a package kept in this one
    FGuid PackageGuid{};                     // 0x54
};
FArchive& operator<<(FArchive& ar, FObjectExport& entry); // 82494700

constexpr DWORD EF_ForcedExport = 1; // stored here though it belongs to an other package

// an object in an other file (0x28 bytes)
struct FObjectImport {
    FName ObjectName;                    // 0x00
    INT OuterIndex = 0;                  // 0x08
    FName ClassPackage;                  // 0x0c
    FName ClassName;                     // 0x14
    UObject* Object = nullptr;           // 0x1c
    ULinkerLoad* SourceLinker = nullptr; // 0x20
    INT SourceIndex = -1;                // 0x24, the export there
};
FArchive& operator<<(FArchive& ar, FObjectImport& entry); // 82494878

// port: the exports of a file, in pieces of 1024. a level has over thirty thousand, three megabytes that had to be one free piece
class FExportMap {
public:
    FExportMap() = default;
    FExportMap(const FExportMap&) = delete;
    FExportMap& operator=(const FExportMap&) = delete;
    ~FExportMap() { Empty(); }

    INT Num() const { return Count; }
    FObjectExport& operator()(INT i) { return Pieces(i / PerPiece)[i % PerPiece]; }
    const FObjectExport& operator()(INT i) const { return Pieces(i / PerPiece)[i % PerPiece]; }
    FObjectExport& Add()
    {
        if (Count == Pieces.Num() * PerPiece)
            Pieces.AddItem(static_cast<FObjectExport*>(appMalloc(PerPiece * sizeof(FObjectExport))));
        return *new (&(*this)(Count++)) FObjectExport;
    }
    void Empty()
    {
        for (INT i = 0; i < Count; i++)
            (*this)(i).~FObjectExport();
        for (INT i = 0; i < Pieces.Num(); i++)
            appFree(Pieces(i));
        Pieces.Empty();
        Count = 0;
    }
    void CountBytes(FArchive& ar) const { ar.CountBytes(Count * sizeof(FObjectExport), Pieces.Num() * PerPiece * sizeof(FObjectExport)); }

private:
    static constexpr INT PerPiece = 1024;
    TArray<FObjectExport*> Pieces;
    INT Count = 0;
};

class ULinker : public UObject {
    DECLARE_CLASS(ULinker, UObject, UObject, 0x10000008, "Core", "Engine")

    UPackage* LinkerRoot;            // 0x3c
    FPackageFileSummary Summary;     // 0x40
    TArray<FName> NameMap;           // 0xa8
    TArray<FObjectImport> ImportMap; // 0xb4
    FExportMap ExportMap;            // 0xc0
    FString Filename;                // 0xcc
    QWORD ContextFlags;              // 0xd8, objects with none of these are not loaded

    ULinker(UPackage* root, const TCHAR* filename); // 82494cd0
    void StaticConstructor();                       // 82494db0
    void Serialize(FArchive& ar) override;          // 82494e78

    FString GetImportPathName(INT index) const;     // 82494f98
    FString GetExportPathName(INT index) const;     // 824955f0
    FString GetImportFullName(INT index) const;     // 82495c28
    FString GetExportFullName(INT index) const;     // 82495d40
    FName GetExportClassPackage(INT index) const;   // 82497a98
    FName GetExportClassName(INT index) const;      // 82497b90

protected:
    // for the class only
    ULinker() : ContextFlags(0) {}
};

class ULinkerLoad : public ULinker, public FArchive {
    DECLARE_CLASS(ULinkerLoad, ULinker, UObject, 0x10000008, "Core", "Engine")

    using UObject::operator delete;
    using FArchive::operator<<;

    // a loader for the file, or the one the package has. it has read nothing yet.
    static ULinkerLoad* CreateLinkerAsync(UPackage* root, const TCHAR* filename, DWORD loadFlags); // 82495ea0
    // reads the tables of the file, at most for so many seconds. 0 when there is more to do.
    UBOOL Tick(FLOAT timeLimit, UBOOL useTimeLimit); // 82495fb8

    void LoadAllObjects();            // 82498720
    INT GetNumBulkDataLoaders() const { return BulkDataLoaders.Num(); }
    // makes the object of an export or import, or returns the one there is
    UObject* CreateExport(INT index); // 82498aa0
    UObject* CreateImport(INT index); // 824990d0
    // finds the export behind an import
    void VerifyImport(INT index);     // 82497c70
    // gives up the objects of the file and closes it
    UBOOL IsInitialized() const { return HasFinishedInitialization; }
    virtual void DetachAllBulkData(UBOOL ensureBulkDataIsLoaded);  // 0xc8, 824996b8
    virtual void Detach(UBOOL ensureAllBulkDataIsLoaded);          // 0xcc, 824993a0
    void BeginDestroy() override;                                  // 82499580

    void Serialize(FArchive& ar) override { ULinker::Serialize(ar); }

    // as an archive. the loader reads what objects ask for.
    void Serialize(void* data, INT length) override { Loader->Serialize(data, length); } // 82499a78
    const BYTE* TakeInPlace(INT length) override { return Loader->TakeInPlace(length); }
    FName NameAt(const BYTE* at) const; // port: a name of the file at a place in memory (from version 0x15b on)
    void Preload(UObject* object) override;               // 82498820
    FArchive& operator<<(UObject*& object) override;      // 824997d8
    FArchive& operator<<(FName& name) override;           // 82499880
    FName GetArchiveName() const override;                // 82497c10
    ULinkerLoad* GetLinker() override { return this; }    // 8249ac58
    INT Tell() override { return Loader->Tell(); }        // 824997a8
    INT TotalSize() override { return Loader->TotalSize(); }          // 824997c0
    void Seek(INT position) override { Loader->Seek(position); }      // 82499790
    void AttachBulkData(UObject* owner, FUntypedBulkData* data) override;                 // 824995c8
    void DetachBulkData(FUntypedBulkData* data, UBOOL ensureBulkDataIsLoaded) override;   // 82499628
    UBOOL Precache(INT offset, INT size) override { return Loader->Precache(offset, size); } // 82499778

    DWORD LoadFlags;                          // 0x14c
    UBOOL Verified;                           // 0x150
    INT ExportHash[256];                      // 0x154
    TArray<FUntypedBulkData*> BulkDataLoaders; // 0x554
    FArchive* Loader;                         // 0x560, the file

private:
    ULinkerLoad(UPackage* root, const TCHAR* filename, DWORD loadFlags);
    ULinkerLoad() = default;

    // the steps of Tick. each returns 0 when the time is over before it is done.
    UBOOL CreateLoader();                 // 824961d0
    UBOOL SerializePackageFileSummary();  // 82496ae0
    UBOOL SerializeNameMap();             // 82497008
    UBOOL SerializeImportMap();           // 82497228
    UBOOL FixupImportMap();               // 824973c0
    UBOOL SerializeExportMap();           // 82497600
    UBOOL CreateExportHash();             // 824977e0
    UBOOL FinalizeCreation();             // 824979a8
    UBOOL IsTimeLimitExceeded(INT granularity = 1); // 82496118

    UBOOL VerifyImportInner(INT index);   // 82498128
    UBOOL IsExportOfImport(const FObjectExport& entry, INT index, const FObjectImport& import) const;
    UObject* IndexToObject(INT index);
    INT HashIndex(FName object, FName className, FName classPackage) const
    {
        return (object.Index + className.Index * 7 + classPackage.Index * 31) & 255;
    }

    // how far the steps are
    INT NameMapIndex;                        // 0x564
    INT ImportMapIndex;                      // 0x568
    INT ExportMapIndex;                      // 0x56c
    INT ExportHashIndex;                     // 0x570
    UBOOL HasSerializedPackageFileSummary;   // 0x574
    UBOOL HasFixedUpImportMap;               // 0x578
    UBOOL HasFoundExports;                   // 0x57c
    UBOOL HasFinishedInitialization;         // 0x580
    UBOOL TimeLimitExceeded;                 // 0x584
    INT TimeLimitCallCount;                  // 0x588
    UBOOL UseTimeLimit;                      // 0x58c
    FLOAT TimeLimit;                         // 0x590
    DOUBLE TickStartTime;                    // 0x594
};

// writes a package. the tables turn an object or name of the game into its number in the file.
class ULinkerSave : public ULinker, public FArchive {
    DECLARE_CLASS(ULinkerSave, ULinker, UObject, 0x10000008, "Core", "Engine")

    using UObject::operator delete;
    using FArchive::operator<<;

    FArchive* Saver;            // 0x14c, the file
    TArray<INT> ObjectIndices;  // 0x150, by the index of the object
    TArray<INT> NameIndices;    // 0x15c, by the index of the name

    void BeginDestroy() override;                                                 // 82499c90
    void Serialize(FArchive& ar) override { ULinker::Serialize(ar); }
    void Serialize(void* data, INT length) override { Saver->Serialize(data, length); } // 82499d18
    FArchive& operator<<(UObject*& object) override;                              // 8249aa90
    FArchive& operator<<(FName& name) override;                                   // 8249ab10
    INT Tell() override { return Saver->Tell(); }                                 // 82499d00
    void Seek(INT position) override { Saver->Seek(position); }                   // 82499ce8

private:
    ULinkerSave() : Saver(nullptr) {} // 8249a828
};

// knows where the package files are. a null language looks for the current one.
class FPackageFileCache {
public:
    // looks through the folders of the ini file again
    virtual void CachePaths() = 0;                                                            // 0x00
    // remembers a file by its name. 0 when there is another one with that name and override is not set.
    virtual UBOOL CachePackage(const TCHAR* path, UBOOL override, UBOOL warn) = 0;            // 0x04
    // prefers a file for the language of the game
    virtual UBOOL FindPackageFile(const TCHAR* name, const FGuid* guid, FString& file, const TCHAR* language = nullptr) = 0; // 0x08
    virtual TArray<FString> GetPackageFileList() = 0;                                         // 0x0c
    // files of downloaded content go before the others
    virtual UBOOL CacheDownloadedPackage(const TCHAR* path, INT userIndex) = 0;               // 0x10
    virtual void ClearDownloadedPackages(INT userIndex) = 0;                                  // 0x14
};

// 0x2c bytes, 820e4878
class FMapPackageFileCache : public FPackageFileCache {
public:
    void CachePaths() override;                                                               // 82330d30
    UBOOL CachePackage(const TCHAR* path, UBOOL override, UBOOL warn) override;               // 82330ac0
    UBOOL FindPackageFile(const TCHAR* name, const FGuid* guid, FString& file, const TCHAR* language) override; // 82331038
    TArray<FString> GetPackageFileList() override;                                            // 82331618
    UBOOL CacheDownloadedPackage(const TCHAR* path, INT userIndex) override;                  // 82331820
    void ClearDownloadedPackages(INT userIndex) override;                                     // 82331920

private:
    void CachePath(const TCHAR* folder);                                                      // 82330480

    struct FDownloadedFile {
        FString Path;
        INT UserIndex;
    };
    TMap<FString, FString> Files;                // 0x04
    TMap<FString, FDownloadedFile> Downloaded;   // 0x18
};
extern FPackageFileCache* GPackageFileCache; // 82be81e0

// a package file that is in memory before its loader asks for it
struct FPackagePrecacheInfo {
    volatile INT* PendingReads; // above 0 while it is still being read
    void* PackageData;
    INT PackageDataSize;
};
extern TMap<FString, FPackagePrecacheInfo> GPackagePrecacheMap; // 82bbece4

// starts to read a whole package into memory for its loader (82499a90)
void appPreloadPackage(const TCHAR* name);

// 8242c098: reads a file ahead in the background
FArchive* appCreateAsyncReader(const TCHAR* filename);
