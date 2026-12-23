// the texts a client and a server exchange until the player is in the world.
#include "UnMisc.h"
#include "UnNavigation.h"
#include "UnNetwork.h"
#include "UnParse.h"
#include "UnScript.h"

namespace {

constexpr INT ENGINE_VERSION = 0x993;     // 2451
constexpr INT ENGINE_MIN_VERSION = 0x917; // 2327, the oldest that can join
constexpr INT MIN_NET_SPEED = 1800;

// lets the other end read why, then the connection is over
void Refuse(UNetConnection* connection)
{
    connection->FlushNet();
    connection->State = USOCK_Closed;
}

void ReceivedHello(UNetConnection* connection, const TCHAR* text)
{
    INT remoteMinVersion = 219, remoteVersion = 219;
    Parse(text, TEXT("MINVER="), remoteMinVersion);
    Parse(text, TEXT("VER="), remoteVersion);
    if (remoteVersion < ENGINE_MIN_VERSION || remoteMinVersion > ENGINE_VERSION) {
        connection->Logf(TEXT("UPGRADE MINVER=%i VER=%i"), ENGINE_MIN_VERSION, ENGINE_VERSION);
        Refuse(connection);
        return;
    }
    connection->NegotiatedVer = remoteVersion < ENGINE_VERSION ? remoteVersion : ENGINE_VERSION;
    connection->Challenge = INT(appCycles());
    connection->Logf(TEXT("CHALLENGE VER=%i CHALLENGE=%i STATS=%i"), connection->NegotiatedVer, connection->Challenge, 0);
    connection->FlushNet();
}

void ReceivedHave(UNetConnection* connection, const TCHAR* text)
{
    FGuid guid{};
    ParseGuid(text, TEXT("GUID="), guid);
    TArray<FPackageInfo>& list = connection->PackageMap->List;
    for (INT i = 0; i < list.Num(); i++) {
        if (!(list(i).Guid == guid))
            continue;
        Parse(text, TEXT("GEN="), list(i).RemoteGeneration);
        connection->PackageMap->Compute();
        // it was to be removed as soon as the client had it
        if (RemoveItem(connection->PendingRemovePackageGuids, guid) > 0)
            connection->PackageMap->RemovePackage(static_cast<UPackage*>(list(i).Parent), 0);
        return;
    }
    connection->Logf(TEXT("FAILURE"));
    connection->Close();
}

void ReceivedUnload(UNetConnection* connection, const TCHAR* text)
{
    FGuid guid{};
    ParseGuid(text, TEXT("GUID="), guid);
    for (INT i = 0; i < connection->PendingPackageInfos.Num(); i++) {
        if (connection->PendingPackageInfos(i).Guid == guid) {
            connection->PendingPackageInfos.Remove(i);
            connection->Logf(TEXT("ABORT GUID=%s"), *GuidToString(guid));
            break;
        }
    }
    connection->PackageMap->RemovePackageByGuid(guid);
}

void ReceivedLogin(UWorld* world, UNetConnection* connection, const TCHAR* text)
{
    INT response = 0;
    if (!Parse(text, TEXT("RESPONSE="), response) || GEngine->ChallengeResponse(connection->Challenge) != response) {
        connection->Logf(TEXT("FAILCODE CHALLENGE"));
        Refuse(connection);
        return;
    }
    TCHAR url[1024] = {};
    Parse(text, TEXT("URL="), url, 1024);
    connection->RequestURL = url;
    const TCHAR* options = url;
    while (*options && *options != '?')
        options++;

    FString error, failCode;
    world->GetWorldInfo()->Game->eventPreLogin(options, connection->LowLevelGetRemoteAddress(), error, failCode);
    if (error != TEXT("")) {
        connection->Logf(TEXT("FAILURE %s"), *error);
        if (**failCode)
            connection->Logf(TEXT("FAILCODE %s"), *failCode);
        Refuse(connection);
        return;
    }
    world->WelcomePlayer(connection);
}

void ReceivedJoin(UWorld* world, UNetConnection* connection)
{
    connection->PackageMap->Compute();
    FString error;
    connection->Actor = world->SpawnPlayActor(connection, ROLE_AutonomousProxy, ParseURL(nullptr, *connection->RequestURL, TRAVEL_Absolute), error);
    if (!connection->Actor) {
        connection->Logf(TEXT("FAILURE %s"), *error);
        Refuse(connection);
        return;
    }

    // the world may have changed since the client was welcomed
    FString map;
    if (GIsInSeamlessTravel)
        map = GetSeamlessTravelMapName();
    else if (!connection->Actor->HasClientLoadedCurrentWorld())
        map = GWorld->GetOutermost()->GetName();
    if (map != TEXT(""))
        connection->Actor->eventClientTravel(map, TRAVEL_Relative, 1);
}

void ReceivedJoinSplit(UWorld* world, UNetConnection* connection)
{
    UChildConnection* const child = world->NetDriver->CreateChild(connection);
    FString error;
    if (!world->SpawnPlayActor(child, ROLE_AutonomousProxy, ParseURL(nullptr, *connection->RequestURL, TRAVEL_Absolute), error)) {
        RemoveItem(connection->Children, child);
        connection->Logf(TEXT("FAILURE %s"), *error);
        Refuse(connection);
    }
}

void ReceivedByClient(UWorld* world, UNetConnection* connection, const TCHAR* text)
{
    if (ParseCommand(&text, TEXT("FAILURE"))) {
        // the player's own handling comes first
        if (GEngine->GamePlayers.Num() && GEngine->GamePlayers(0) && GEngine->GamePlayers(0)->Actor
            && GEngine->GamePlayers(0)->Actor->eventNotifyConnectionLost())
            return;
        GEngine->SetClientTravel(TEXT("?closed"), TRAVEL_Absolute);
        ShowUnableToConnect();
    } else if (ParseCommand(&text, TEXT("BRAWL"))) {
        GEngine->SetClientTravel(TEXT("?failed"), TRAVEL_Absolute);
    } else if (ParseCommand(&text, TEXT("USES"))) {
        FPackageInfo info;
        UNetConnection::ParsePackageInfo(text, info);
        connection->PackageMap->AddPackageInfo(info);
        // they are checked in the order they came
        if (connection->PendingPackageInfos.Num() > 0 || !world->VerifyPackageInfo(info))
            connection->PendingPackageInfos.AddItem(info);
    } else if (ParseCommand(&text, TEXT("UNLOAD"))) {
        ReceivedUnload(connection, text);
    }
}

} // namespace

// 82379dc8
void AGameInfo::eventPreLogin(const FString& Options, const FString& Address, FString& ErrorMessage, FString& FailCode)
{
    struct {
        FString Options;
        FString Address;
        FString ErrorMessage;
        FString FailCode;
    } parms = {Options, Address, ErrorMessage, FailCode};
    ProcessEvent(FindFunctionChecked(ENGINE_PreLogin), &parms);
    ErrorMessage = parms.ErrorMessage;
    FailCode = parms.FailCode;
}

// 82379f80
UBOOL APlayerController::eventNotifyConnectionLost()
{
    UBOOL result = 0;
    ProcessEvent(FindFunctionChecked(ENGINE_NotifyConnectionLost), &result);
    return result;
}

void APlayerController::eventClientTravel(const FString& URL, BYTE TravelType, UBOOL bSeamless)
{
    struct {
        FString URL;
        BYTE TravelType;
        BITFIELD : 0;
        BITFIELD bSeamless : 1;
    } parms = {URL, TravelType, DWORD(bSeamless != 0)};
    ProcessEvent(FindFunctionChecked(ENGINE_ClientTravel), &parms);
}

// 82377410
void UWorld::NotifyReceivedText(UNetConnection* connection, const TCHAR* text)
{
    if (ParseCommand(&text, TEXT("USERFLAG"))) {
        connection->UserFlags = appAtoi(text);
        return;
    }
    if (NetDriver->ServerConnection) {
        ReceivedByClient(this, connection, text);
        return;
    }

    if (ParseCommand(&text, TEXT("HELLO"))) {
        ReceivedHello(connection, text);
    } else if (ParseCommand(&text, TEXT("NETSPEED"))) {
        const INT rate = appAtoi(text), maxRate = NetDriver->MaxClientRate;
        connection->CurrentNetSpeed = rate < MIN_NET_SPEED ? MIN_NET_SPEED : rate < maxRate ? rate : maxRate;
    } else if (ParseCommand(&text, TEXT("HAVE"))) {
        ReceivedHave(connection, text);
    } else if (ParseCommand(&text, TEXT("ABORT"))) {
        FGuid guid{};
        ParseGuid(text, TEXT("GUID="), guid);
        if (RemoveItem(connection->PendingRemovePackageGuids, guid) > 0)
            connection->PackageMap->RemovePackageByGuid(guid);
    } else if (ParseCommand(&text, TEXT("SKIP"))) {
        FGuid guid{};
        ParseGuid(text, TEXT("GUID="), guid);
        if (connection->PackageMap) {
            TArray<FPackageInfo>& list = connection->PackageMap->List;
            for (INT i = 0; i < list.Num(); i++) {
                if (list(i).Guid == guid) {
                    list.Remove(i);
                    break;
                }
            }
        }
    } else if (ParseCommand(&text, TEXT("LOGIN"))) {
        ReceivedLogin(this, connection, text);
    } else if (ParseCommand(&text, TEXT("JOIN")) && !connection->Actor) {
        ReceivedJoin(this, connection);
    } else if (ParseCommand(&text, TEXT("JOINSPLIT"))) {
        ReceivedJoinSplit(this, connection);
    }
}
