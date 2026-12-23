// a client on its way into the game of a server: the talk before the map is loaded, and the files that are missing here.
#include "EngineEnums.h"
#include "EngineNames.h"
#include "UnInit.h"
#include "UnLinker.h"
#include "UnMisc.h"
#include "UnNavigation.h"
#include "UnNetwork.h"
#include "UnParse.h"
#include "UnWorld.h"

namespace {

constexpr INT EngineVersionNumber = 2451;
constexpr INT MinNetVersionNumber = 2327;
constexpr DWORD PKG_Need = 0x8000; // still to be fetched from the server

FString EngineError(const TCHAR* key) { return Localize(TEXT("Errors"), key, TEXT("Engine")); }

} // namespace

// 824febd8
void UPendingLevel::FinishDestroy()
{
    NetDriver = nullptr;
    Super::FinishDestroy();
}

// 824fed10
void UNetPendingLevel::Connect(const FURL& url)
{
    constexpr INT Platform = 4;
    URL = url;
    Error = TEXT("");
    NetDriver = nullptr;
    UClass* const c = StaticLoadClass(UNetDriver::StaticClass(), nullptr, TEXT("engine-ini:Engine.Engine.NetworkDevice"));
    NetDriver = static_cast<UNetDriver*>(StaticConstructObject(c, GObjTransientPkg));
    if (!NetDriver->InitConnect(this, URL, Error)) {
        NetDriver = nullptr;
        return;
    }
    NetDriver->ServerConnection->FOutputDevice::Logf(
        TEXT("HELLO P=%i REVISION=0 MINVER=%i VER=%i"), Platform, MinNetVersionNumber, EngineVersionNumber);
    NetDriver->ServerConnection->FlushNet();
}

// 824ff878
void UNetPendingLevel::ReceiveNextFile(UNetConnection* connection)
{
    const TArray<FPackageInfo>& packages = connection->PackageMap->List;
    for (INT i = 0; i < packages.Num(); i++)
        if (packages(i).PackageFlags & PKG_Need) {
            connection->ReceiveFile(i);
            return;
        }
    if (connection->Download)
        connection->Download->CleanUp();
}

// 824ff8d0
void UNetPendingLevel::Tick(FLOAT deltaTime)
{
    if (NetDriver->ServerConnection->State == USOCK_Closed && !appStricmp(*Error, TEXT(""))) {
        Error = EngineError(TEXT("ConnectionFailed"));
        return;
    }
    NetDriver->TickDispatch(deltaTime);
    NetDriver->TickFlush();
}

// 824ff9c0
void UNetPendingLevel::SendJoin()
{
    bSentJoinRequest = 1;
    NetDriver->ServerConnection->FOutputDevice::Logf(TEXT("JOIN"));
    NetDriver->ServerConnection->FlushNet();
}

// 824ff478
UBOOL UNetPendingLevel::TrySkipFile()
{
    UDownload* const download = NetDriver->ServerConnection->Download;
    return download && download->TrySkipFile();
}

// 824fee48
void UNetPendingLevel::NotifyReceivedText(UNetConnection* connection, const TCHAR* text)
{
    if (ParseCommand(&text, TEXT("UPGRADE"))) {
        constexpr FLOAT MessageSeconds = 6.f;
        INT minVersion = 0, version = 0;
        Parse(text, TEXT("MINVER="), minVersion);
        Parse(text, TEXT("VER="), version);
        // a newer server hides the message, there is no update to offer here
        if (minVersion <= EngineVersionNumber)
            GEngine->SetProgress(*EngineError(TEXT("ConnectionFailed")), *EngineError(TEXT("ServerOutdated")), MessageSeconds);
        else
            GEngine->SetProgress(TEXT(""), TEXT(""), -1.f);
    } else if (ParseCommand(&text, TEXT("USES"))) {
        FPackageInfo info;
        UNetConnection::ParsePackageInfo(text, info);
        connection->PackageMap->AddPackageInfo(info);
    } else if (ParseCommand(&text, TEXT("UNLOAD"))) {
        FGuid guid{};
        ParseGuid(text, TEXT("GUID="), guid);
        connection->PackageMap->RemovePackageByGuid(guid);
    } else if (ParseCommand(&text, TEXT("FAILURE"))) {
        connection->Close();
        APlayerController* const player
            = GEngine->GamePlayers.Num() && GEngine->GamePlayers(0) ? GEngine->GamePlayers(0)->Actor : nullptr;
        if (!player || !player->eventNotifyConnectionLost()) {
            GEngine->SetClientTravel(TEXT("?closed"), TRAVEL_Absolute);
            ShowUnableToConnect();
        }
    } else if (ParseCommand(&text, TEXT("FAILCODE"))) {
        // nothing is done with the reason
    } else if (ParseCommand(&text, TEXT("USERFLAG"))) {
        connection->UserFlags = appAtoi(text);
    } else if (ParseCommand(&text, TEXT("CHALLENGE"))) {
        Parse(text, TEXT("VER="), connection->NegotiatedVer);
        Parse(text, TEXT("CHALLENGE="), connection->Challenge);
        // the map and the game are the server's
        FURL login = URL;
        login.Map = TEXT("");
        for (INT i = login.Op.Num() - 1; i >= 0; i--)
            if (!appStricmp(*login.Op(i).Left(5), TEXT("game=")))
                login.Op.Remove(i);
        UNetConnection* const server = NetDriver->ServerConnection;
        server->FOutputDevice::Logf(TEXT("NETSPEED %i"), connection->CurrentNetSpeed);
        server->FOutputDevice::Logf(
            TEXT("LOGIN RESPONSE=%i URL=%s"), GEngine->ChallengeResponse(connection->Challenge), *URLToString(login));
        server->FlushNet();
    } else if (ParseCommand(&text, TEXT("DLMGR"))) {
        TArray<UNetConnection::FDownloadInfo>& list = connection->DownloadInfo;
        UNetConnection::FDownloadInfo info;
        Parse(text, TEXT("CLASS="), info.ClassName);
        Parse(text, TEXT("PARAMS="), info.Params);
        ParseUBOOL(text, TEXT("COMPRESSION="), info.Compression);
        info.Class = StaticLoadClass(UDownload::StaticClass(), nullptr, *info.ClassName);
        if (info.Class)
            list.AddItem(info);
    } else if (ParseCommand(&text, TEXT("WELCOME"))) {
        Parse(text, TEXT("LEVEL="), URL.Map);
        Parse(text, TEXT("CHALLENGE="), connection->Challenge);
        ReceiveNextFile(connection);
        bSuccessfullyConnected = 1;
    }
}

// 824ff4d8
void UNetPendingLevel::NotifyReceivedFile(UNetConnection* connection, INT packageIndex, const TCHAR* error, UBOOL bSkipped)
{
    TArray<FPackageInfo>& packages = connection->PackageMap->List;
    FPackageInfo& info = packages(packageIndex);
    if (*error) {
        // the next way to get files, or none is left
        if (connection->DownloadInfo.Num() > 1) {
            connection->DownloadInfo.Remove(0);
            ReceiveNextFile(connection);
        } else if (!appStricmp(*Error, TEXT(""))) {
            const FString name = info.Parent ? info.Parent->GetName() : FString(TEXT("None"));
            Error = Printf(*EngineError(TEXT("DownloadFailed")), *name, error);
        }
        return;
    }

    info.PackageFlags &= ~PKG_Need;
    FilesNeeded--;
    if (bSkipped) {
        packages.Remove(packageIndex);
        ReceiveNextFile(connection);
        return;
    }
    constexpr DWORD LoadFlags = 0x2082;
    UPackage* const package = CreatePackage(nullptr, *info.PackageName.ToString());
    info.Parent = package;
    if (++GObjBeginLoadCount == 1)
        FlushAsyncLoading();
    const ULinkerLoad* const linker = GetPackageLinker(package, nullptr, LoadFlags, nullptr, &info.Guid);
    EndLoad();
    if (linker && linker->Summary.Guid == info.Guid) {
        const FGuid& guid = linker->Summary.Guid;
        const FString text = Printf(TEXT("%08X%08X%08X%08X"), guid.A, guid.B, guid.C, guid.D);
        NetDriver->ServerConnection->FOutputDevice::Logf(TEXT("HAVE GUID=%s GEN=%i"), *text, linker->Summary.Generations.Num());
    } else {
        Error = Printf(TEXT("Package '%s' version mismatch"), info.Parent ? *info.Parent->GetName() : TEXT("None"));
        NetDriver->ServerConnection->Close();
    }
    ReceiveNextFile(connection);
}
