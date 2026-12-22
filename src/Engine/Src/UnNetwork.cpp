#include "UnNetwork.h"
#include "UnMisc.h"
#include "UnProp.h"

IMPLEMENT_CLASS(UPackageMapLevel)
IMPLEMENT_CLASS(UPackageMapSeekFree)
IMPLEMENT_CLASS(UNetDriver)
IMPLEMENT_CLASS(UChannel)
IMPLEMENT_CLASS(UControlChannel)
IMPLEMENT_CLASS(UActorChannel)
IMPLEMENT_CLASS(UFileChannel)
IMPLEMENT_CLASS(UNetConnection)
IMPLEMENT_CLASS(UChildConnection)
IMPLEMENT_CLASS(UDownload)
IMPLEMENT_CLASS(UChannelDownload)
IMPLEMENT_CLASS(UPendingLevel)
IMPLEMENT_CLASS(UNetPendingLevel)

UClass* UChannel::ChannelClasses[CHTYPE_MAX];

UBOOL FPacketSimulationSettings::ParseSettings(const TCHAR* text)
{
    UBOOL found = Parse(text, TEXT("PktLoss="), PktLoss);
    found |= Parse(text, TEXT("PktOrder="), PktOrder);
    found |= Parse(text, TEXT("PktLag="), PktLag);
    found |= Parse(text, TEXT("PktDup="), PktDup);
    found |= Parse(text, TEXT("PktLagVariance="), PktLagVariance);
    return found;
}

void UPackageMapLevel::StaticConstructor() { Class->EmitObjectReference(OffsetIn(this, &Connection)); }

void UNetDriver::StaticConstructor()
{
    const auto add = [this]<class T>(T*, const TCHAR* name, const void* member) {
        return UProperty::NewNative<T>(Class, name, OffsetIn(this, member), CPF_Config, TEXT("Client"));
    };
    UFloatProperty* number = nullptr;
    UIntProperty* integer = nullptr;
    add(number, TEXT("ConnectionTimeout"), &ConnectionTimeout);
    add(number, TEXT("InitialConnectTimeout"), &InitialConnectTimeout);
    add(number, TEXT("KeepAliveTime"), &KeepAliveTime);
    add(number, TEXT("RelevantTimeout"), &RelevantTimeout);
    add(number, TEXT("SpawnPrioritySeconds"), &SpawnPrioritySeconds);
    add(number, TEXT("ServerTravelPause"), &ServerTravelPause);
    add(integer, TEXT("MaxClientRate"), &MaxClientRate);
    add(integer, TEXT("MaxInternetClientRate"), &MaxInternetClientRate);
    add(integer, TEXT("NetServerMaxTickRate"), &NetServerMaxTickRate);
    add(static_cast<UBoolProperty*>(nullptr), TEXT("AllowDownloads"), &AllowDownloads)->BitMask = 1;
    add(integer, TEXT("MaxDownloadSize"), &MaxDownloadSize);
    add(static_cast<UStrProperty*>(nullptr), TEXT("NetConnectionClassName"), &NetConnectionClassName);
    UArrayProperty* managers = add(static_cast<UArrayProperty*>(nullptr), TEXT("DownloadManagers"), &DownloadManagers);
    managers->Inner = UProperty::NewInner<UStrProperty>(managers, TEXT("StrProperty0"));
    PacketSimulationSettings.ParseSettings(GCmdLine);

    Class->EmitObjectArrayReference(OffsetIn(this, &ClientConnections));
    Class->EmitObjectReference(OffsetIn(this, &ServerConnection));
    Class->EmitObjectReference(OffsetIn(this, &MasterMap));
    Class->EmitObjectReference(OffsetIn(this, &RoleProperty));
    Class->EmitObjectReference(OffsetIn(this, &RemoteRoleProperty));
    Class->EmitObjectReference(OffsetIn(this, &NetConnectionClass));
}
void UNetDriver::InitializeIntrinsicPropertyValues()
{
    MaxClientRate = 15000;
    MaxInternetClientRate = 10000;
}

void UControlChannel::InitializeIntrinsicPropertyValues()
{
    ChannelClasses[CHTYPE_Control] = Class;
    ChType = CHTYPE_Control;
}
void UActorChannel::StaticConstructor()
{
    Class->EmitObjectReference(OffsetIn(this, &Actor));
    Class->EmitObjectReference(OffsetIn(this, &ActorClass));
}
void UActorChannel::InitializeIntrinsicPropertyValues()
{
    ChannelClasses[CHTYPE_Actor] = Class;
    ChType = CHTYPE_Actor;
}
void UFileChannel::InitializeIntrinsicPropertyValues()
{
    ChannelClasses[CHTYPE_File] = Class;
    ChType = CHTYPE_File;
}

void UNetConnection::StaticConstructor()
{
    Class->EmitObjectReference(OffsetIn(this, &PackageMap));
    Class->ReferenceTokenStream.AddItem(UClass::ReferenceFixedArray | OffsetIn(this, &Channels));
    Class->ReferenceTokenStream.AddItem(sizeof(Channels[0]));
    Class->ReferenceTokenStream.AddItem(MAX_CHANNELS);
    Class->EmitObjectReference(OffsetIn(this, &Channels));
    Class->ReferenceTokenStream(Class->ReferenceTokenStream.Num() - 1) += 1u << 24; // the array ends with it
    Class->EmitObjectReference(OffsetIn(this, &Download));
    Class->EmitObjectArrayReference(OffsetIn(this, &OpenChannels));
}
void UNetConnection::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    ::SerializeObject(ar, PackageMap);
    for (UChannel*& channel : Channels)
        ::SerializeObject(ar, channel);
    ::SerializeObject(ar, Download);
}
void UChildConnection::StaticConstructor() { Class->EmitObjectReference(OffsetIn(this, &Parent)); }

void UDownload::StaticConstructor()
{
    DownloadParams = TEXT("");
    UseCompression = 0;
    Class->EmitObjectReference(OffsetIn(this, &Connection));
}
void UChannelDownload::StaticConstructor() { Class->EmitObjectReference(OffsetIn(this, &Ch)); }
void UChannelDownload::InitializeIntrinsicPropertyValues() { DownloadParams = TEXT("Enabled"); }
void UChannelDownload::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    ::SerializeObject(ar, Connection);
    ::SerializeObject(ar, Ch);
}

void UPendingLevel::StaticConstructor() { Class->EmitObjectReference(OffsetIn(this, &NetDriver)); }
void UPendingLevel::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    if (!ar.ArIsLoading && !ar.ArIsSaving)
        ::SerializeObject(ar, NetDriver);
}
