// connections to other machines and what is sent over them. only what loading and the garbage collector need is here.
#pragma once

#include "UnNet.h"
#include "UnOutputDevice.h"
#include "UnWorld.h"

class UNetConnection;
class UDownload;

enum EChannelType {
    CHTYPE_None,
    CHTYPE_Control,
    CHTYPE_Actor,
    CHTYPE_File,
    CHTYPE_MAX = 8,
};

// losses and delays made on purpose, to test with
struct FPacketSimulationSettings {
    INT PktLoss = 0;        // 0x00
    INT PktOrder = 0;       // 0x04
    INT PktDup = 0;         // 0x08
    INT PktLag = 0;         // 0x0c
    INT PktLagVariance = 0; // 0x10

    // true when the text had one of them
    UBOOL ParseSettings(const TCHAR* text); // 824f6f70
};

class UPackageMapLevel : public UPackageMap {
    DECLARE_CLASS(UPackageMapLevel, UPackageMap, UObject, 0x8, "Engine", "Engine")

    UNetConnection* Connection; // 0x70

    void StaticConstructor(); // 824f4900
};
class UPackageMapSeekFree : public UPackageMapLevel {
    DECLARE_CLASS(UPackageMapSeekFree, UPackageMapLevel, UObject, 0x8, "Engine", "Engine")
};

class UNetDriver : public USubsystem {
    DECLARE_CLASS(UNetDriver, USubsystem, UObject, 0x1000000d, "Engine", "Engine")

    TArray<UNetConnection*> ClientConnections; // 0x44
    UNetConnection* ServerConnection;          // 0x50
    FNetworkNotify* Notify;                    // 0x54
    UPackageMap* MasterMap;                    // 0x58
    FLOAT ConnectionTimeout;                   // 0x64
    FLOAT InitialConnectTimeout;               // 0x68
    FLOAT KeepAliveTime;                       // 0x6c
    FLOAT RelevantTimeout;                     // 0x70
    FLOAT SpawnPrioritySeconds;                // 0x74
    FLOAT ServerTravelPause;                   // 0x78
    INT MaxClientRate;                         // 0x7c
    INT MaxInternetClientRate;                 // 0x80
    INT NetServerMaxTickRate;                  // 0x84
    UBOOL AllowDownloads;                      // 0x88
    UObject* RoleProperty;                     // 0x90
    UObject* RemoteRoleProperty;               // 0x94
    INT MaxDownloadSize;                       // 0xa0
    TArray<FString> DownloadManagers;          // 0xa4
    FString NetConnectionClassName;            // 0xf8
    UClass* NetConnectionClass;                // 0x104
    FPacketSimulationSettings PacketSimulationSettings; // 0x118

    void StaticConstructor();                 // 824f5630
    void InitializeIntrinsicPropertyValues(); // 824f5c10
};

class UChannel : public UObject {
    DECLARE_CLASS(UChannel, UObject, UObject, 0x10000009, "Engine", "Engine")

    INT ChType; // 0x50

    static UClass* ChannelClasses[CHTYPE_MAX]; // 82bfa830
};
class UControlChannel : public UChannel, public FOutputDevice {
    DECLARE_CLASS(UControlChannel, UChannel, UObject, 0x8, "Engine", "Engine")

    using UObject::Serialize;
    void InitializeIntrinsicPropertyValues(); // 824fa588
    void Serialize(const TCHAR* text, DWORD event) override { NOT_DECOMPILED(0x824fbd10); }
};
class UActorChannel : public UChannel {
    DECLARE_CLASS(UActorChannel, UChannel, UObject, 0x8, "Engine", "Engine")

    AActor* Actor;      // 0x6c
    UClass* ActorClass; // 0x70

    void StaticConstructor();                 // 824fc1c8
    void InitializeIntrinsicPropertyValues(); // 824fa6c0
};
class UFileChannel : public UChannel {
    DECLARE_CLASS(UFileChannel, UChannel, UObject, 0x8, "Engine", "Engine")

    UDownload* Download = nullptr; // 0x68

    void InitializeIntrinsicPropertyValues(); // 824fa750
};

class UNetConnection : public UPlayer, public FOutputDevice {
    DECLARE_CLASS(UNetConnection, UPlayer, UObject, 0x1000000d, "Engine", "Engine")

    static constexpr INT MAX_CHANNELS = 1023;

    FURL URL;                         // 0x6c
    UPackageMap* PackageMap;          // 0xb0
    UChannel* Channels[MAX_CHANNELS]; // 0xeb0
    UDownload* Download;              // 0x4ee4
    TArray<UChannel*> OpenChannels;   // 0x4f20

    UNetConnection() : URL(DefaultURL()) {}
    void StaticConstructor();              // 8243b7a0
    void Serialize(FArchive& ar) override; // 8243bac0
    void Serialize(const TCHAR* text, DWORD event) override { NOT_DECOMPILED(0x8243d028); }
};
// a second player on the machine at the other end
class UChildConnection : public UNetConnection {
    DECLARE_CLASS(UChildConnection, UNetConnection, UObject, 0x1000000c, "Engine", "Engine")

    UNetConnection* Parent; // 0x4f58

    void StaticConstructor(); // 8243b890
};

class UDownload : public UObject {
    DECLARE_CLASS(UDownload, UObject, UObject, 0x1000000d, "Engine", "Engine")

    UNetConnection* Connection; // 0x3c
    FString DownloadParams;     // 0x48
    UBOOL UseCompression;       // 0x54

    void StaticConstructor(); // 824f9060
};
class UChannelDownload : public UDownload {
    DECLARE_CLASS(UChannelDownload, UDownload, UObject, 0xc, "Engine", "Engine")

    UFileChannel* Ch; // 0x468

    void StaticConstructor();                 // 824f9fa8
    void InitializeIntrinsicPropertyValues(); // 824f9fe0
    void Serialize(FArchive& ar) override;    // 824f9ff0
};

// a level that is on its way
class UPendingLevel : public ULevelBase, public FNetworkNotify {
    DECLARE_CLASS(UPendingLevel, ULevelBase, UObject, 0x1, "Engine", "Engine")

    UNetDriver* NetDriver; // 0x94
    FString Error;         // 0xa4

    void StaticConstructor();              // 824feb38
    void Serialize(FArchive& ar) override; // 824feb70
};
class UNetPendingLevel : public UPendingLevel {
    DECLARE_CLASS(UNetPendingLevel, UPendingLevel, UObject, 0x8, "Engine", "Engine")
};
