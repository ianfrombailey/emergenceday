// what the drivers of all kinds of networks have in common, and the packages a connection agrees on.
#include "UnFile.h"
#include "UnInit.h"
#include "UnMisc.h"
#include "UnNavigation.h"
#include "UnNetwork.h"
#include "UnOutputDevices.h"
#include "UnParse.h"
#include "UnProp.h"
#include <algorithm>

static UBOOL IsNetServer() { return !GWorld->NetDriver || !GWorld->NetDriver->ServerConnection; }

// a server takes the control channel and files, a client only actors
UBOOL UWorld::NotifyAcceptingChannel(UChannel* channel)
{
    if (channel->Connection->Driver->ServerConnection)
        return channel->ChType == CHTYPE_Actor;
    return (channel->ChIndex == 0 && channel->ChType == CHTYPE_Control) || channel->ChType == CHTYPE_File;
}

UBOOL UWorld::NotifySendingFile(UNetConnection* connection, FGuid guid) { return !NetDriver->ServerConnection; }

// 824f53e8
UNetDriver::UNetDriver()
{
    StatPeriod = 1.f;
    if (ObjectFlags & RF_ClassDefaultObject)
        return;
    RoleProperty = StaticFindObject(UProperty::StaticClass(), AActor::StaticClass(), TEXT("Role"));
    RemoteRoleProperty = StaticFindObject(UProperty::StaticClass(), AActor::StaticClass(), TEXT("RemoteRole"));
    MasterMap = static_cast<UPackageMap*>(StaticConstructObject(UPackageMap::StaticClass(), GObjTransientPkg));
    ProfileStats = ParseParam(GCmdLine, TEXT("profilestats"));
}

static void LogPackages(FOutputDevice& ar, const UPackageMap& map)
{
    for (INT i = 0; i < map.List.Num(); i++) {
        const FPackageInfo& info = map.List(i);
        ar.Logf(TEXT("      Package %i: Name - %s, LocalGeneration - %i, RemoteGeneration - %i, BaseIndex - %i, ObjectCount - %i"),
            i, *info.PackageName.ToString(), info.LocalGeneration, info.RemoteGeneration, info.ObjectBase, info.ObjectCount);
    }
}

static void LogChannels(FOutputDevice& ar, const UNetConnection& connection)
{
    for (INT i = 0; i < connection.OpenChannels.Num(); i++) {
        UChannel* const channel = connection.OpenChannels(i);
        ar.Logf(TEXT("      Channel %i: %s"), channel->ChIndex, *channel->Describe());
    }
}

// 824f6328
UBOOL UNetDriver::Exec(const TCHAR* cmd, FOutputDevice& ar)
{
    const auto forEachConnection = [&](auto log) {
        if (ServerConnection) {
            ar.Logf(TEXT("   Server %s"), *ServerConnection->LowLevelDescribe());
            log(*ServerConnection);
        }
        for (INT i = 0; i < ClientConnections.Num(); i++) {
            ar.Logf(TEXT("   Client %s"), *ClientConnections(i)->LowLevelDescribe());
            log(*ClientConnections(i));
        }
    };
    if (ParseCommand(&cmd, TEXT("SOCKETS"))) {
        ar.Logf(TEXT("Connections:"));
        forEachConnection([&](const UNetConnection& connection) { LogChannels(ar, connection); });
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("PACKAGEMAP"))) {
        ar.Logf(TEXT("Package Map:"));
        forEachConnection([&](const UNetConnection& connection) { LogPackages(ar, *connection.PackageMap); });
        return 1;
    }
    if (!PacketSimulationSettings.ParseSettings(cmd))
        return 0;
    if (ServerConnection)
        ServerConnection->PacketSimulationSettings = PacketSimulationSettings;
    else
        for (INT i = 0; i < ClientConnections.Num(); i++)
            ClientConnections(i)->PacketSimulationSettings = PacketSimulationSettings;
    return 1;
}

UBOOL UNetDriver::InitConnectionClass()
{
    if (!NetConnectionClass)
        NetConnectionClass = StaticLoadClass(UNetConnection::StaticClass(), nullptr, *NetConnectionClassName);
    return NetConnectionClass != nullptr;
}

UBOOL UNetDriver::InitNotify(FNetworkNotify* notify)
{
    InitConnectionClass();
    Notify = notify;
    return 1;
}

static void TellStandbyCheat(UBOOL bCheating, UBOOL& bTriggered)
{
    if (!GEngine)
        return;
    for (INT i = 0; i < GEngine->GamePlayers.Num(); i++)
        if (GEngine->GamePlayers(i)) {
            APlayerController* const pc = GEngine->GamePlayers(i)->Actor;
            BITFIELD parms = bCheating ? 0x80000000 : 0;
            pc->ProcessEvent(pc->FindFunctionChecked(ENGINE_HandleStandbyCheat), &parms);
            bTriggered = bCheating;
            return;
        }
}

// a player who stops the line for a moment gains from it. silence of all connections at once shows that.
void UNetDriver::CheckStandbyCheat()
{
    if (!bIsStandbyCheckingEnabled || (!ClientConnections.Num() && !ServerConnection)) {
        if (bHasStandbyCheatTriggered)
            TellStandbyCheat(0, bHasStandbyCheatTriggered);
        return;
    }
    FLOAT silence = JoinInProgressStandbyWaitTime;
    if (!ServerConnection)
        silence /= GWorld->NetDriver->ClientConnections.Num();
    silence = silence < 0.2f ? 0.2f : std::min(silence, JoinInProgressStandbyWaitTime);
    if (Time <= silence * 0.5 + StandbyCheckTime && !bHasStandbyCheatTriggered)
        return;
    StandbyCheckTime = FLOAT(Time);

    const auto isHeard = [&](const UNetConnection* connection) { return Time - connection->LastReceiveTime < silence; };
    UBOOL bHeard = ServerConnection && isHeard(ServerConnection);
    if (!ServerConnection)
        for (INT i = 0; i < ClientConnections.Num() && !bHeard; i++)
            bHeard = isHeard(ClientConnections(i));
    if (bHeard == (bHasStandbyCheatTriggered != 0))
        TellStandbyCheat(!bHeard, bHasStandbyCheatTriggered);
}

void UNetDriver::TickDispatch(FLOAT deltaTime)
{
    SendCycles = 0;
    RecvCycles = 0;
    Time += deltaTime;
    CheckStandbyCheat();
    if (!ServerConnection)
        for (INT i = ClientConnections.Num() - 1; i >= 0; i--)
            if (ClientConnections(i)->State == USOCK_Closed)
                ClientConnections(i)->CleanUp();
}

void UNetDriver::TickFlush()
{
    if (Time - StatUpdateTime > StatPeriod) {
        InBytes = OutBytes = InPackets = OutPackets = InBunches = OutBunches = InPacketsLost = OutPacketsLost = 0;
        StatUpdateTime = Time;
    }
    if (ServerConnection)
        ServerConnection->Tick();
    for (INT i = 0; i < ClientConnections.Num(); i++)
        ClientConnections(i)->Tick();
}

void UNetDriver::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    // these references are for the collector only
    ar << reinterpret_cast<TArray<UObject*>&>(ClientConnections);
    ar << reinterpret_cast<UObject*&>(ServerConnection) << reinterpret_cast<UObject*&>(MasterMap);
    ar << RoleProperty << RemoteRoleProperty;
}

void UNetDriver::FinishDestroy()
{
    if (!(ObjectFlags & RF_ClassDefaultObject)) {
        if (ServerConnection)
            ServerConnection->CleanUp();
        // each one takes itself out of the list
        while (ClientConnections.Num())
            ClientConnections(0)->CleanUp();
        LowLevelDestroy();
        if (GNetObjectNotify == this)
            GNetObjectNotify = nullptr;
        MasterMap = nullptr;
    }
    Super::FinishDestroy();
}

void UNetDriver::NotifyActorDestroyed(AActor* actor)
{
    ForcedInitialReplicationMap.Remove(actor);
    for (INT i = ClientConnections.Num() - 1; i >= 0; i--) {
        UNetConnection* const connection = ClientConnections(i);
        if (actor->bNetTemporary)
            RemoveItem(connection->SentTemporaries, actor);
        if (UActorChannel* const channel = connection->ActorChannels.FindRef(actor))
            channel->Close();
    }
}

UChildConnection* UNetDriver::CreateChild(UNetConnection* parent)
{
    UChildConnection* const child = static_cast<UChildConnection*>(UObject::StaticConstructObject(UChildConnection::StaticClass(), UObject::GObjTransientPkg));
    child->Driver = this;
    child->URL = FURL();
    child->State = parent->State;
    child->URL.Host = parent->URL.Host;
    child->Parent = parent;
    child->PackageMap = parent->PackageMap;
    child->CurrentNetSpeed = parent->CurrentNetSpeed;
    parent->Children.AddItem(child);
    return child;
}

void UNetDriver::NotifyNetPackageAdded(UPackage* package)
{
    if (GIsRequestingExit || !GWorld || !IsNetServer())
        return;
    MasterMap->AddPackage(package);
    for (INT i = 0; i < ClientConnections.Num(); i++)
        if (ClientConnections(i))
            ClientConnections(i)->AddNetPackage(package);
}

void UNetDriver::NotifyNetPackageRemoved(UPackage* package)
{
    if (GIsRequestingExit || !GWorld || !IsNetServer())
        return;
    MasterMap->RemovePackage(package, 1);
    for (INT i = 0; i < ClientConnections.Num(); i++)
        if (ClientConnections(i))
            ClientConnections(i)->RemoveNetPackage(package);
}

// the numbers of the members of a class go with it
void UNetDriver::NotifyNetObjectRemoved(UObject* object)
{
    UClass* const c = Cast<UClass>(object);
    if (!c)
        return;
    MasterMap->RemoveClassNetCache(c);
    for (INT i = 0; i < ClientConnections.Num(); i++)
        ClientConnections(i)->PackageMap->RemoveClassNetCache(c);
    if (ServerConnection)
        ServerConnection->PackageMap->RemoveClassNetCache(c);
}

FString GuidToString(const FGuid& guid) { return Printf(TEXT("%08X%08X%08X%08X"), guid.A, guid.B, guid.C, guid.D); }

// 8232e050: 32 hexadecimal digits
UBOOL ParseGuid(const TCHAR* text, const TCHAR* match, FGuid& guid)
{
    TCHAR digits[256];
    if (!Parse(text, match, digits, 256))
        return 0;
    DWORD parts[4] = {};
    INT length = 0;
    while (digits[length])
        length++;
    for (INT i = 0; length == 32 && i < 32; i++) {
        const TCHAR c = digits[i];
        const INT digit = c >= '0' && c <= '9' ? c - '0' : (c | 0x20) - 'a' + 10;
        parts[i / 8] = parts[i / 8] << 4 | digit;
    }
    guid.A = parts[0];
    guid.B = parts[1];
    guid.C = parts[2];
    guid.D = parts[3];
    return 1;
}

// 8243c1b0: the text of USES
void UNetConnection::ParsePackageInfo(const TCHAR* text, FPackageInfo& info)
{
    ParseGuid(text, TEXT("GUID="), info.Guid);
    Parse(text, TEXT("GEN="), info.RemoteGeneration);
    Parse(text, TEXT("SIZE="), info.FileSize);
    INT flags = info.PackageFlags;
    if (Parse(text, TEXT("FLAGS="), flags))
        info.PackageFlags = flags;
    TCHAR name[128];
    if (Parse(text, TEXT("PKG="), name, 128))
        info.PackageName = FName(name);
    if (Parse(text, TEXT("BASEPKG="), name, 128))
        info.ForcedExportBasePackageName = FName(name);
}

void UNetConnection::SendPackageInfo(const FPackageInfo& info)
{
    const UPackage* const package = static_cast<const UPackage*>(info.Parent);
    const FString base = package ? package->ForcedExportBasePackageName.ToString() : FString(TEXT("None"));
    FOutputDevice::Logf(TEXT("USES GUID=%s PKG=%s FLAGS=%i SIZE=%i GEN=%i BASEPKG=%s"), *GuidToString(info.Guid),
        *info.PackageName.ToString(), info.PackageFlags, info.FileSize, info.LocalGeneration, *base);
}

void UNetConnection::AddNetPackage(UPackage* package)
{
    if (!IsNetServer() || !PackageMap || !bWelcomed)
        return;
    RemoveItem(PendingRemovePackageGuids, package->Guid);
    SendPackageInfo(PackageMap->List(PackageMap->AddPackage(package)));
}

void UNetConnection::RemoveNetPackage(UPackage* package)
{
    if (!IsNetServer() || !PackageMap)
        return;
    // the client may still answer about it
    if (!PackageMap->RemovePackageOnlyIfSynced(package))
        PendingRemovePackageGuids.AddItem(package->Guid);
    FOutputDevice::Logf(TEXT("UNLOAD GUID=%s"), *GuidToString(package->Guid));
}

void UNetConnection::ReceiveFile(INT packageIndex)
{
    if (!DownloadInfo.Num()) {
        FDownloadInfo info;
        info.Class = UChannelDownload::StaticClass();
        info.ClassName = TEXT("Engine.UChannelDownload");
        DownloadInfo.AddItem(info);
    }
    Download = static_cast<UDownload*>(UObject::StaticConstructObject(DownloadInfo(0).Class, UObject::GObjTransientPkg));
    Download->ReceiveFile(this, packageIndex, *DownloadInfo(0).Params, DownloadInfo(0).Compression);
}

// 82323988: only for actors of the level, the others are sent whole
void AActor::SetForcedInitialReplicatedProperty(UProperty* property, UBOOL bAdd)
{
    if ((!bStatic && !bNoDelete) || !property || !IsA(property->GetOwnerClass()) || !(property->PropertyFlags & CPF_Net))
        return;
    if (WorldInfo->NetMode == NM_Client || WorldInfo->NetMode == NM_Standalone || !GWorld->NetDriver)
        return;
    auto& map = GWorld->NetDriver->ForcedInitialReplicationMap;
    TArray<UProperty*>* const properties = map.Find(this);
    if (bAdd) {
        if (properties)
            properties->AddUniqueItem(property);
        else
            map.Set(this, TArray<UProperty*>()).AddItem(property);
    } else if (properties) {
        RemoveItem(*properties, property);
        if (!properties->Num())
            map.Remove(this);
    }
}

// 824280e8: a client sends no more moves than its line can take
FLOAT GetEngineMaxTickRate(UEngine* engine)
{
    const UNetDriver* const driver = GWorld->NetDriver;
    if (!driver)
        return 0.f;
    if (!GIsClient)
        return std::clamp(driver->NetServerMaxTickRate, 10, 120);
    if (!driver->ServerConnection)
        return 0.f;
    const INT speed = driver->ServerConnection->CurrentNetSpeed;
    const FLOAT rate = speed / GWorld->GetWorldInfo()->MoveRepSize;
    return speed > 10000 ? rate : std::clamp(rate, 10.f, 90.f);
}
