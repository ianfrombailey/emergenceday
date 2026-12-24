// files that a client gets from the server before it can join: they go to a temporary file, then into the cache folder.
#include "UnClass.h"
#include "UnConfig.h"
#include "UnFile.h"
#include "UnMisc.h"
#include "UnNetwork.h"
#include "UnSystem.h"
#include "UnWorld.h"

constexpr INT COMPRESSED_FileTag = 5678;
constexpr FLOAT PROGRESS_Seconds = 4.f;
constexpr DWORD PKG_ClientOptional = 0x2;

void DecompressPackageFile(FArchive& in, FArchive& out); // 824f8b68 with the five steps of the codec

static void CopyText(TCHAR (&target)[256], const TCHAR* source)
{
    INT i = 0;
    for (; i < 255 && source[i]; i++)
        target[i] = source[i];
    target[i] = 0;
}

// 823319e0
static void CreateTempFilename(const TCHAR* folder, TCHAR (&name)[256])
{
    static INT TempCounter = 0; // 82c0e8e0
    do
        CopyText(name, *Printf(TEXT("%s%04X.tmp"), folder, TempCounter++));
    while (GFileManager->FileSize(name) > 0);
}

static FString LocalizeEngineError(const TCHAR* key) { return Localize(TEXT("Errors"), key, TEXT("Engine")); }
static FString LocalizeEngineProgress(const TCHAR* key) { return Localize(TEXT("Progress"), key, TEXT("Engine")); }
static FString ParentName(const FPackageInfo* info) { return info->Parent ? info->Parent->GetName() : FString(TEXT("None")); }
static FString GuidText(const FGuid& guid) { return Printf(TEXT("%08X%08X%08X%08X"), guid.A, guid.B, guid.C, guid.D); }

// 824f90c0
UBOOL UDownload::TrySkipFile()
{
    if (!RecvFileAr || !(Info->PackageFlags & PKG_ClientOptional))
        return 0;
    bSkippedFile = 1;
    return 1;
}

// 824f9100
void UDownload::ReceiveFile(UNetConnection* connection, INT packageIndex, const TCHAR* params, UBOOL bCompression)
{
    Connection = connection;
    PackageIndex = packageIndex;
    Info = &connection->PackageMap->List(packageIndex);
}

// 824f9120
void UDownload::ReceivedData(BYTE* data, INT count)
{
    if (!Transferred && !RecvFileAr) {
        GFileManager->MakeDirectory(*GSys->CachePath);
        CreateTempFilename(*GSys->CachePath, TempFilename);
        RecvFileAr = GFileManager->CreateFileWriter(TempFilename);
    }
    if (!RecvFileAr) {
        DownloadError(*LocalizeEngineError(TEXT("NetOpen")));
        return;
    }
    if (count > 0)
        RecvFileAr->Serialize(data, count);
    if (RecvFileAr->ArIsError) {
        DownloadError(*Printf(*LocalizeEngineError(TEXT("NetWrite")), TempFilename));
        return;
    }
    Transferred += count;
    const TCHAR* const key = Info->PackageFlags & PKG_ClientOptional ? TEXT("ReceiveOptionalFile") : TEXT("ReceiveFile");
    const FString title = Printf(*LocalizeEngineProgress(key), *ParentName(Info));
    const FString message = Printf(*LocalizeEngineProgress(TEXT("ReceiveSize")), Info->FileSize / 1024,
        static_cast<DOUBLE>(static_cast<FLOAT>(Transferred) * 100.f / static_cast<FLOAT>(Info->FileSize)));
    Connection->Driver->Notify->NotifyProgress(*title, *message, PROGRESS_Seconds);
}

// 824f9548
void UDownload::DownloadError(const TCHAR* error) { CopyText(Error, error); }

// the server sent the file packed, the plain one takes its place under a new name
static void UnpackDownload(UDownload* download)
{
    TCHAR packedName[256];
    CopyText(packedName, download->TempFilename);
    CreateTempFilename(*GSys->CachePath, download->TempFilename);
    FArchive* const reader = GFileManager->CreateFileReader(packedName);
    FArchive* const writer = GFileManager->CreateFileWriter(download->TempFilename);
    if (!reader || !writer) {
        download->DownloadError(*LocalizeEngineError(TEXT("NetOpen")));
    } else {
        INT tag = 0;
        reader->Serialize(&tag, sizeof(tag));
        if (tag == COMPRESSED_FileTag) {
            FString originalName;
            *reader << originalName;
            DecompressPackageFile(*reader, *writer);
        } else {
            download->DownloadError(*LocalizeEngineError(TEXT("NetSize")));
        }
    }
    if (reader) {
        GFileManager->Delete(packedName);
        delete reader;
    }
    delete writer;
}

// 824f9550: the cache names a file after its guid, cache.ini knows the package's name
void UDownload::DownloadDone()
{
    delete RecvFileAr;
    RecvFileAr = nullptr;
    FNetworkNotify* const notify = Connection->Driver->Notify;
    if (bSkippedFile) {
        GFileManager->Delete(TempFilename);
        notify->NotifyProgress(TEXT("Success"), *Printf(TEXT("Skipped '%s'"), *ParentName(Info)), PROGRESS_Seconds);
        notify->NotifyReceivedFile(Connection, PackageIndex, TEXT(""), 1);
        return;
    }
    const FString cachedName = Printf(TEXT("%s\\%s.uxx"), *GSys->CachePath, *GuidText(Info->Guid));
    if (!Error[0] && !Transferred)
        DownloadError(*Printf(*LocalizeEngineError(TEXT("NetRefused")), *ParentName(Info)));
    if (!Error[0] && bIsCompressed)
        UnpackDownload(this);
    if (!Error[0] && GFileManager->FileSize(TempFilename) != Info->FileSize)
        DownloadError(*LocalizeEngineError(TEXT("NetSize")));
    if (!Error[0] && !GFileManager->Move(*cachedName, TempFilename))
        DownloadError(*LocalizeEngineError(TEXT("NetMove")));
    if (!Error[0]) {
        FConfigCache cacheConfig;
        cacheConfig.SetString(TEXT("Cache"), *GuidText(Info->Guid), *ParentName(Info), *Printf(TEXT("%s\\cache.ini"), *GSys->CachePath));
        notify->NotifyProgress(TEXT("Success"), *Printf(TEXT("Received '%s'"), *ParentName(Info)), PROGRESS_Seconds);
        notify->NotifyReceivedFile(Connection, PackageIndex, Error, 0);
        cacheConfig.Flush(1);
    } else {
        GFileManager->Delete(TempFilename);
        notify->NotifyReceivedFile(Connection, PackageIndex, Error, 0);
    }
}

// 824f9ec0
void UDownload::CleanUp()
{
    if (RecvFileAr) {
        delete RecvFileAr;
        RecvFileAr = nullptr;
        GFileManager->Delete(TempFilename);
    }
    if (Connection && Connection->Download == this)
        Connection->Download = nullptr;
    Connection = nullptr;
}

// 824fa058: the server is told to stop
UBOOL UChannelDownload::TrySkipFile()
{
    if (!Ch || !UDownload::TrySkipFile())
        return 0;
    FOutBunch bunch(Ch, 1);
    FString command(TEXT("SKIP"));
    bunch << command;
    bunch.bReliable = 1;
    Ch->SendBunch(&bunch, 0);
    return 1;
}

// 824fa118: the first bunch asks for the package with this guid
void UChannelDownload::ReceiveFile(UNetConnection* connection, INT packageIndex, const TCHAR* params, UBOOL bCompression)
{
    UDownload::ReceiveFile(connection, packageIndex, params, bCompression);
    Ch = static_cast<UFileChannel*>(Connection->CreateChannel(CHTYPE_File, 1));
    if (!Ch) {
        DownloadError(*LocalizeEngineError(TEXT("ChAllocate")));
        DownloadDone();
        return;
    }
    Ch->Download = this;
    Ch->PackageIndex = PackageIndex;
    FOutBunch bunch(Ch, 0);
    bunch << Info->Guid.A << Info->Guid.B << Info->Guid.C << Info->Guid.D;
    bunch.bReliable = 1;
    Ch->SendBunch(&bunch, 0);
}

// 8254a850
void UDownload::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    ar << reinterpret_cast<UObject*&>(Connection);
}

// 824f9f60
void UDownload::FinishDestroy()
{
    CleanUp();
    Super::FinishDestroy();
}

// 824fa350
void UChannelDownload::FinishDestroy()
{
    if (Ch && Ch->Download == this)
        Ch->Download = nullptr;
    Ch = nullptr;
    Super::FinishDestroy();
}
