// connections to other machines and what is sent over them.
#pragma once

#include "UnBits.h"
#include "UnNet.h"
#include "UnOutputDevice.h"
#include "UnWorld.h"

class UNetConnection;
class UChildConnection;
class UActorChannel;
class UDownload;
class FSocket;
struct sockaddr_in;

extern UBOOL GIsInSeamlessTravel; // 82c0c8f8

enum EChannelType {
    CHTYPE_None,
    CHTYPE_Control,
    CHTYPE_Actor,
    CHTYPE_File,
    CHTYPE_MAX = 8,
};

enum EConnectionState {
    USOCK_Invalid,
    USOCK_Closed,
    USOCK_Pending,
    USOCK_Open,
};

constexpr DWORD MAX_PACKETID = 0x4000;
constexpr DWORD MAX_CHSEQUENCE = 1024;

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

// data of a channel that arrived
class FInBunch : public FBitReader {
public:
    explicit FInBunch(UNetConnection* connection);
    using FBitReader::operator<<;
    FArchive& operator<<(UObject*& object) override; // 82568b18
    FArchive& operator<<(FName& name) override;      // 82568b80

    INT PacketId = 0;           // 0x80
    FInBunch* Next = nullptr;   // 0x84
    UNetConnection* Connection; // 0x88
    INT ChIndex = 0;            // 0x8c
    INT ChType = 0;             // 0x90
    INT ChSequence = 0;         // 0x94
    BYTE bOpen = 0;             // 0x98
    BYTE bClose = 0;            // 0x99
    BYTE bReliable = 0;         // 0x9a
};

// data of a channel that is to be sent. reliable ones are kept until the other end has them.
class FOutBunch : public FBitWriter {
public:
    FOutBunch() : FBitWriter(0) {}
    FOutBunch(UChannel* channel, BYTE bInClose); // 82568bd0
    using FBitWriter::operator<<;
    FArchive& operator<<(UObject*& object) override; // 82568cb8
    FArchive& operator<<(FName& name) override;      // 82568c68

    FOutBunch* Next = nullptr;   // 0x80
    UChannel* Channel = nullptr; // 0x84
    DOUBLE Time = 0.0;           // 0x88
    UBOOL ReceivedAck = 0;       // 0x90
    INT ChIndex = 0;             // 0x94
    INT ChType = 0;              // 0x98
    INT ChSequence = 0;          // 0x9c
    INT PacketId = 0;            // 0xa0
    BYTE bOpen = 0;              // 0xa4
    BYTE bClose = 0;             // 0xa5
    BYTE bReliable = 0;          // 0xa6
};

FString GuidToString(const FGuid& guid);
UBOOL ParseGuid(const TCHAR* text, const TCHAR* match, FGuid& guid); // 8232e050

// the map a seamless travel goes to, empty when there is none
FString GetSeamlessTravelMapName(); // 82379cf0
// tells the player in the menu that the connection failed
void ShowUnableToConnect(); // 821fbc60

class UPackageMapLevel : public UPackageMap {
    DECLARE_CLASS(UPackageMapLevel, UPackageMap, UObject, 0x8, "Engine", "Engine")

    UNetConnection* Connection; // 0x70

    void StaticConstructor(); // 824f4900
    UBOOL CanSerializeObject(UObject* object) override;                        // 824f4938
    UBOOL SerializeObject(FArchive& ar, UClass* c, UObject*& object) override; // 824f4b00
};
class UPackageMapSeekFree : public UPackageMapLevel {
    DECLARE_CLASS(UPackageMapSeekFree, UPackageMapLevel, UObject, 0x8, "Engine", "Engine")

    UBOOL SerializeObject(FArchive& ar, UClass* c, UObject*& object) override; // 824f5148
    // objects are sent by name, so there are no tables of packages and indices
    UBOOL SupportsPackage(UObject* package) override { return 1; }           // 0xcc, 823e2388
    UBOOL SupportsObject(UObject* object) override { return 1; }             // 0xd0, 823e2388
    void Compute() override {}                                               // 0xdc, 82482408
    void AddNetPackages() override {}                                        // 0xe0, 82482408
    INT AddPackage(UPackage* package) override { return -1; }                // 0xe4, 822ba090
    void Copy(UPackageMap* other) override {}                                // 0xec, 82482408
    INT ObjectToIndex(UObject* object) override { return -1; }               // 0xf0, 822ba090
    UObject* IndexToObject(INT index, UBOOL bLoad) override { return nullptr; } // 0xf4, 82790788
};

class UNetDriver : public USubsystem, public FNetObjectNotify {
    DECLARE_CLASS(UNetDriver, USubsystem, UObject, 0x1000000d, "Engine", "Engine")

    TArray<UNetConnection*> ClientConnections; // 0x44
    UNetConnection* ServerConnection;          // 0x50
    FNetworkNotify* Notify;                    // 0x54
    UPackageMap* MasterMap;                    // 0x58
    DOUBLE Time;                               // 0x5c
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
    UBOOL ProfileStats;                        // 0x8c
    UObject* RoleProperty;                     // 0x90
    UObject* RemoteRoleProperty;               // 0x94
    DWORD SendCycles;                          // 0x98
    DWORD RecvCycles;                          // 0x9c
    INT MaxDownloadSize;                       // 0xa0
    TArray<FString> DownloadManagers;          // 0xa4
    // since the last update of the statistics
    DWORD InBytes;                             // 0xb0
    DWORD OutBytes;                            // 0xb4
    DWORD InPackets;                           // 0xb8
    DWORD OutPackets;                          // 0xbc
    DWORD InBunches;                           // 0xc0
    DWORD OutBunches;                          // 0xc4
    DWORD InPacketsLost;                       // 0xc8
    DWORD OutPacketsLost;                      // 0xcc
    DWORD InOutOfOrderPackets;                 // 0xd0
    TMap<AActor*, TArray<UProperty*>> ForcedInitialReplicationMap; // 0xd8, always sent with a new actor
    DOUBLE StatUpdateTime;                     // 0xec
    FLOAT StatPeriod;                          // 0xf4
    FString NetConnectionClassName;            // 0xf8
    UClass* NetConnectionClass;                // 0x104
    FPacketSimulationSettings PacketSimulationSettings; // 0x118

    UBOOL bIsStandbyCheckingEnabled;           // 0x108
    UBOOL bHasStandbyCheatTriggered;           // 0x10c
    FLOAT StandbyCheckTime;                    // 0x110
    FLOAT JoinInProgressStandbyWaitTime;       // 0x114

    UNetDriver(); // 824f53e8
    UBOOL Exec(const TCHAR* cmd, FOutputDevice& ar) override; // 824f6328
    void Serialize(FArchive& ar) override;                    // 824f61b8
    void FinishDestroy() override;                            // 824f6250
    virtual UBOOL InitConnectionClass();                      // 0xcc, 824f5d10
    virtual void LowLevelDestroy() {}                         // 0xd0
    virtual FString LowLevelGetNetworkNumber() { return FString(); } // 0xd4
    virtual UBOOL InitConnect(FNetworkNotify* notify, FURL& url, FString& error) { return 0; } // 0xdc
    virtual void TickDispatch(FLOAT deltaTime);               // 0xe8, 824f5de8
    virtual UBOOL InitListen(FNetworkNotify* notify, FURL& url, FString& error) { return 0; } // 0xe0
    virtual void TickFlush();                                 // 0xe4, 824f5c28
    virtual void NotifyActorDestroyed(AActor* actor);         // 0xec, 824f6b40
    virtual UChildConnection* CreateChild(UNetConnection* parent); // 0xf0, 824f6bd8
    void NotifyNetPackageAdded(UPackage* package) override;   // 824f6cf0
    void NotifyNetPackageRemoved(UPackage* package) override; // 824f6da8
    void NotifyNetObjectRemoved(UObject* object) override;    // 824f6e58
    UBOOL InitNotify(FNetworkNotify* notify);                 // 824f5d98, what listening and connecting begin with
    void CheckStandbyCheat();

    void StaticConstructor();                 // 824f5630
    void InitializeIntrinsicPropertyValues(); // 824f5c10
};

class UChannel : public UObject {
    DECLARE_CLASS(UChannel, UObject, UObject, 0x10000009, "Engine", "Engine")

    static constexpr INT RELIABLE_BUFFER = 128;

    UNetConnection* Connection;  // 0x3c
    BITFIELD OpenAcked : 1;      // 0x40
    BITFIELD Closing : 1;
    BITFIELD OpenTemporary : 1;  // opened by a bunch that is not reliable
    BITFIELD Broken : 1;         // what comes is not understood and is ignored
    BITFIELD bTornOff : 1;       // the actor lives on without the server
    INT ChIndex;                 // 0x44
    UBOOL OpenedLocally;         // 0x48
    INT OpenPacketId;            // 0x4c
    INT ChType;                  // 0x50
    INT NumInRec;                // 0x54
    INT NumOutRec;               // 0x58
    INT NegotiatedVer;           // 0x5c
    FInBunch* InRec;             // 0x60
    FOutBunch* OutRec;           // 0x64

    virtual void Init(UNetConnection* connection, INT chIndex, UBOOL bOpenedLocally); // 0xc8, 824fac80
    virtual void SetClosingFlag() { Closing = 1; }                       // 0xcc, 824face8
    virtual void Close();                       // 0xd0, 824facf8
    virtual FString Describe();                 // 0xd4, 824fb938
    virtual void ReceivedBunch(FInBunch& bunch) {} // 0xd8
    virtual void ReceivedNak(INT nakPacketId);  // 0xdc, 824fb9e0
    virtual void Tick();                        // 0xe0, 824fb040
    virtual void CleanUp();                     // 0xe4, 824fad78
    void FinishDestroy() override;              // 824fae90
    void ConditionalCleanUp()
    {
        if (!(ObjectFlags & RF_ChannelCleanedUp)) {
            ObjectFlags |= RF_ChannelCleanedUp;
            CleanUp();
        }
    }
    void ReceivedAcks(); // 824faf08
    void ReceivedRawBunch(FInBunch& bunch); // 824fb220
    // 1 when it closed the channel
    UBOOL ReceivedSequencedBunch(FInBunch& bunch); // 824fb148
    INT SendBunch(FOutBunch* bunch, UBOOL bMerge); // 824fb548, returns the number of the packet
    INT MaxSendBytes() const;                      // 824fb000, what still fits in the packet

    static constexpr QWORD RF_ChannelCleanedUp = 0x2000000000000000;

    static UClass* ChannelClasses[CHTYPE_MAX]; // 82bfa830
};
class UControlChannel : public UChannel, public FOutputDevice {
    DECLARE_CLASS(UControlChannel, UChannel, UObject, 0x8, "Engine", "Engine")

    using UObject::Serialize;
    void InitializeIntrinsicPropertyValues(); // 824fa588
    void Serialize(const TCHAR* text, DWORD event) override; // 824fbd10
    void Init(UNetConnection* connection, INT chIndex, UBOOL bOpenedLocally) override; // 824fba40
    FString Describe() override;                 // 824fbf20
    void ReceivedBunch(FInBunch& bunch) override; // 824fba88
    void Tick() override;                        // 824fbdf0
    void QueueMessage(const TCHAR* text);        // 824fbca0

    UBOOL bNeedsEndianInspection; // 0x6c
    TArray<FString> QueuedMessages; // 0x70, texts that wait for room
};
class UActorChannel : public UChannel {
    DECLARE_CLASS(UActorChannel, UChannel, UObject, 0x8, "Engine", "Engine")

    // the packets a property was in last
    struct FPropertyRetirement {
        INT InPacketId = -1;  // 0x0
        INT OutPacketId = -1; // 0x4
        BYTE Reliable = 0;    // 0x8
    };

    UWorld* World;             // 0x68
    AActor* Actor;             // 0x6c
    UClass* ActorClass;        // 0x70
    DOUBLE RelevantTime;       // 0x74
    DOUBLE LastUpdateTime;     // 0x7c
    DOUBLE LastFullUpdateTime; // 0x84
    BITFIELD SpawnAcked : 1;   // 0x8c
    BITFIELD bActorDirty : 1;
    BITFIELD bActorMustStayDirty : 1; // some of it could not be sent
    BITFIELD bActorStillInitial : 1;
    BITFIELD bIsReplicatingActor : 1;
    TArray<BYTE> Recent;       // 0x90, the properties the other end has
    TArray<BYTE> RepEval;      // 0x9c, results of the conditions
    TArray<INT> Dirty;         // 0xa8, lost properties to send again
    TArray<FPropertyRetirement> Retirement; // 0xb4

    void Init(UNetConnection* connection, INT chIndex, UBOOL bOpenedLocally) override; // 824fc038
    void SetClosingFlag() override;               // 824fc128
    void Close() override;                        // 824fc178
    FString Describe() override;                  // 824fe0c8
    void ReceivedBunch(FInBunch& bunch) override; // 824fc7f0
    void ReceivedNak(INT nakPacketId) override;   // 824fc330
    void CleanUp() override;                      // 824fc228
    void SetChannelActor(AActor* actor);          // 824fc3c8
    void ReplicateActor();                        // 824fd2b0

    void StaticConstructor();                 // 824fc1c8
    void InitializeIntrinsicPropertyValues(); // 824fa6c0

private:
    UBOOL ReceiveActor(FInBunch& bunch, UBOOL& bSpawned);
    void ReceiveProperty(FInBunch& bunch, UProperty* property);
    void ReceiveCall(FInBunch& bunch, UFunction* sent);
    UBOOL EvaluateCondition(const FFieldNetCache& entry, const UProperty* property);
    INT* CollectScriptProperties(FClassNetCache* classCache, const BYTE* recent, INT* lastRep);
};
class UFileChannel : public UChannel {
    DECLARE_CLASS(UFileChannel, UChannel, UObject, 0x8, "Engine", "Engine")

    UDownload* Download = nullptr;  // 0x68
    FArchive* SendFileAr = nullptr; // 0x6c
    TCHAR SrcFilename[256];         // 0x70
    INT PackageIndex = 0;           // 0x270
    INT SentData = 0;               // 0x274

    FString Describe() override;                  // 824fe858
    void ReceivedBunch(FInBunch& bunch) override; // 824fe1f0
    void Tick() override;                         // 824fe558
    void CleanUp() override;                      // 824fe7d0
    UBOOL OpenFile(FInBunch& bunch);

    void InitializeIntrinsicPropertyValues(); // 824fa750
};

class UNetConnection : public UPlayer, public FOutputDevice {
    DECLARE_CLASS(UNetConnection, UPlayer, UObject, 0x1000000d, "Engine", "Engine")

    static constexpr INT MAX_CHANNELS = 1023;
    static constexpr INT PACKETS_KEPT = 256;

    // one of the ways to get files from the other end (0x20 bytes)
    struct FDownloadInfo {
        UClass* Class = nullptr; // 0x00
        FString ClassName;       // 0x04
        FString Params;          // 0x10
        UBOOL Compression = 0;   // 0x1c
    };
    // a packet that waits on purpose
    struct FDelayedPacket {
        TArray<BYTE> Data;     // 0x0
        DOUBLE SendTime = 0.0; // 0xc
    };

    UNetDriver* Driver = nullptr;       // 0x64
    INT State = USOCK_Invalid;          // 0x68
    FURL URL;                           // 0x6c
    UPackageMap* PackageMap = nullptr;  // 0xb0
    UBOOL bForceByteSwapping;           // 0xb4
    UBOOL bWelcomed = 0;                // 0xb8, the packages were told
    INT ProtocolVersion = 1;            // 0xbc
    INT MaxPacket = 0;                  // 0xc0, in bytes
    INT PacketOverhead = 0;             // 0xc4, in bytes
    UBOOL InternalAck = 0;              // 0xc8, nothing is acknowledged, all counts as received
    INT Challenge = 0;                  // 0xcc
    INT NegotiatedVer = 2327;           // 0xd0
    INT UserFlags = 0;                  // 0xd4
    FString RequestURL;                 // 0xd8, what the player wants to join with
    FString ValidationResponse;         // 0xf0
    DOUBLE LastReceiveTime;             // 0xfc
    DOUBLE LastSendTime;                // 0x104
    DOUBLE LastTickTime;                // 0x10c
    INT QueuedBytes = 0;                // 0x114, above 0 the line is full
    INT TickCount = 0;                  // 0x118
    FBitWriterMark LastStart;           // 0x11c
    FBitWriterMark LastEnd;             // 0x124
    UBOOL AllowMerge = 0;               // 0x12c
    UBOOL TimeSensitive = 0;            // 0x130
    FOutBunch* LastOutBunch = nullptr;  // 0x134
    FOutBunch LastOut;                  // 0x138
    DOUBLE StatUpdateTime;              // 0x1e0
    FLOAT StatPeriod = 1.f;             // 0x1e8
    FLOAT BestLag = 9999.f;             // 0x1ec
    FLOAT AvgLag = 9999.f;              // 0x1f0
    FLOAT LagAcc = 9999.f;              // 0x1f4
    FLOAT BestLagAcc = 9999.f;          // 0x1f8
    INT LagCount = 0;                   // 0x1fc
    DOUBLE LastTime = 0.0;              // 0x200
    DOUBLE FrameTime = 0.0;             // 0x208
    DOUBLE CumulativeTime = 0.0;        // 0x210
    DOUBLE AverageFrameTime = 0.0;      // 0x218
    INT CountedFrames = 0;              // 0x220
    FBitWriter Out;                     // 0x224
    DOUBLE OutLagTime[PACKETS_KEPT];    // 0x2a4
    INT OutLagPacketId[PACKETS_KEPT];   // 0xaa4
    INT InPacketId = -1;                // 0xea4
    INT OutPacketId = -1;               // 0xea8
    INT OutAckPacketId = -1;            // 0xeac
    UChannel* Channels[MAX_CHANNELS];   // 0xeb0
    INT OutReliable[MAX_CHANNELS];      // 0x1eac
    INT InReliable[MAX_CHANNELS];       // 0x2ea8
    INT PendingOutRec[MAX_CHANNELS];    // 0x3ea4, first number that was not acknowledged when a channel closed
    TArray<INT> QueuedAcks;             // 0x4ea0
    TArray<INT> ResendAcks;             // 0x4eac
    TArray<UChannel*> OpenChannels;     // 0x4eb8
    TArray<AActor*> SentTemporaries;    // 0x4ec4
    TMap<AActor*, UActorChannel*> ActorChannels; // 0x4ed0
    UDownload* Download;                // 0x4ee4
    TArray<FDownloadInfo> DownloadInfo; // 0x4ee8
    TArray<FPackageInfo> PendingPackageInfos; // 0x4ef4, packages of the server that are not checked yet
    FName ClientWorldPackageName;       // 0x4f00
    TArray<FName> ClientVisibleLevelNames; // 0x4f08
    TArray<FGuid> PendingRemovePackageGuids; // 0x4f14
    TArray<UChildConnection*> Children; // 0x4f20
    // what the server considers for this player in this frame
    AActor* Viewer = nullptr;             // 0x4f2c
    AActor** OwnedConsiderList = nullptr; // 0x4f30
    INT OwnedConsiderListSize = 0;        // 0x4f34
    FPacketSimulationSettings PacketSimulationSettings; // 0x4f38
    TArray<FDelayedPacket> Delayed;       // 0x4f4c

    UNetConnection(); // 8243b560
    void StaticConstructor();              // 8243b7a0
    void Serialize(FArchive& ar) override; // 8243bac0
    // a console command goes out on the control channel
    void Serialize(const TCHAR* text, DWORD event) override // 8243d028
    {
        if (Channels[0] && !Channels[0]->Closing)
            static_cast<UControlChannel*>(Channels[0])->Serialize(text, event);
    }
    void FinishDestroy() override;         // 8243be70

    virtual UNetConnection* GetUChildConnection() { return nullptr; }   // 0xc8, 82790788
    virtual FString LowLevelGetRemoteAddress() { return FString(); }    // 0xcc
    virtual FString LowLevelDescribe() { return FString(); }            // 0xd0
    virtual void LowLevelSend(void* data, INT count) {}                 // 0xd4
    virtual void InitOut();                                             // 0xd8, 8243c768
    virtual void AssertValid() {}                                       // 0xdc
    virtual void SendAck(INT ackPacketId, UBOOL bFirstTime = 1);        // 0xe0, 8243da10
    virtual void FlushNet();                                            // 0xe4, 8243c950
    virtual void Tick();                                                // 0xe8, 8243de50
    virtual INT IsNetReady(UBOOL bSaturate);                            // 0xec, 8243d060
    virtual void HandleClientPlayer(APlayerController* pc);             // 0xf0, 8243e520
    virtual void SetActorDirty(AActor* actor);                          // 0xf4, 823cdb58
    virtual void CleanUp();                                             // 0xf8, 8243bbb0
    // the base takes only the sizes, the classes of real connections store the rest
    virtual void InitConnection(UNetDriver* driver, FSocket* socket, const sockaddr_in& remoteAddr, EConnectionState state,
        UBOOL bOpenedLocally, const FURL& url, INT maxPacket = 0, INT packetOverhead = 0); // 0xfc, 8243b8c8
    virtual void ReceivedRawPacket(void* data, INT count);              // 0x100, 8243c8a0

    void Close();                                   // 8243bb40
    static void ParsePackageInfo(const TCHAR* text, FPackageInfo& info); // 8243c1b0
    void SendPackageInfo(const FPackageInfo& info); // 8243c320
    void AddNetPackage(UPackage* package);          // 8243c480
    void RemoveNetPackage(UPackage* package);       // 8243c558
    void ReceiveFile(INT packageIndex);             // 8243e858
    void PreSend(INT sizeBits);                     // 8243d8e0
    void PurgeAcks();                               // 8243d950
    INT SendRawBunch(FOutBunch& bunch, UBOOL bAllowMerge); // 8243daf0
    UChannel* CreateChannel(EChannelType type, UBOOL bOpenedLocally, INT chIndex = -1); // 8243dce8
    void ReceivedPacket(FBitReader& reader);        // 8243d0a0
    // whether the level of an object is visible at the other end
    UBOOL ClientHasInitializedLevelFor(const UObject* object) const; // 8243c680
    // whether the player wants to hear someone
    UBOOL ShouldReplicateVoicePacketFrom(const FUniqueNetId& sender) const; // 8243e948
};
// a second player on the machine at the other end
class UChildConnection : public UNetConnection {
    DECLARE_CLASS(UChildConnection, UNetConnection, UObject, 0x1000000c, "Engine", "Engine")

    UNetConnection* Parent; // 0x4f58

    void StaticConstructor(); // 8243b890
    UNetConnection* GetUChildConnection() override { return this; }
    // the parent does the sending
    FString LowLevelGetRemoteAddress() override { return Parent->LowLevelGetRemoteAddress(); } // 8243b408
    FString LowLevelDescribe() override { return Parent->LowLevelDescribe(); }                 // 8243b448
    void InitOut() override { Parent->InitOut(); }                                             // 8243b488
    void AssertValid() override { Parent->AssertValid(); }                                     // 8243b4a0
    void SendAck(INT, UBOOL) override {}
    void FlushNet() override { Parent->FlushNet(); }                                           // 8243b4b8
    void Tick() override { State = Parent->State; }                                            // 8243b500
    INT IsNetReady(UBOOL bSaturate) override { return Parent->IsNetReady(bSaturate); }         // 8243b4d0
    void HandleClientPlayer(APlayerController* pc) override;                                   // 8243e6a8
    void SetActorDirty(AActor* actor) override { Parent->SetActorDirty(actor); }               // 8243b4e8
    void CleanUp() override;                                                                   // 8243bdf0
};

class UDownload : public UObject {
    DECLARE_CLASS(UDownload, UObject, UObject, 0x1000000d, "Engine", "Engine")

    UNetConnection* Connection; // 0x3c
    INT PackageIndex;           // 0x40, in the package map of the connection
    FPackageInfo* Info;         // 0x44
    FString DownloadParams;     // 0x48
    UBOOL UseCompression;       // 0x54
    FArchive* RecvFileAr;       // 0x58
    TCHAR TempFilename[256];    // 0x5c
    TCHAR Error[256];           // 0x25c
    INT Transferred;            // 0x45c
    UBOOL bSkippedFile;         // 0x460
    UBOOL bIsCompressed;        // 0x464

    void StaticConstructor();       // 824f9060
    void FinishDestroy() override; // 824f9f60
    void Serialize(FArchive& ar) override; // 0x2c, 8254a850
    // leaves a file out that the client can do without
    virtual UBOOL TrySkipFile();                                                                                   // 0xc8, 824f90c0
    virtual void ReceiveFile(UNetConnection* connection, INT packageIndex, const TCHAR* params, UBOOL bCompression); // 0xcc, 824f9100
    virtual void ReceivedData(BYTE* data, INT count);                                                              // 0xd0, 824f9120
    virtual void Tick() {}                                                                                         // 0xd4, 82482408
    virtual void DownloadError(const TCHAR* error);                                                                // 0xd8, 824f9548
    virtual void DownloadDone();                                                                                   // 0xdc, 824f9550
    void CleanUp();                                                                                                // 824f9ec0
};
class UChannelDownload : public UDownload {
    DECLARE_CLASS(UChannelDownload, UDownload, UObject, 0xc, "Engine", "Engine")

    UFileChannel* Ch; // 0x468

    void FinishDestroy() override;                                                                          // 824fa350
    UBOOL TrySkipFile() override;                                                                           // 824fa058
    void ReceiveFile(UNetConnection* connection, INT packageIndex, const TCHAR* params, UBOOL bCompression) override; // 824fa118

    void StaticConstructor();                 // 824f9fa8
    void InitializeIntrinsicPropertyValues(); // 824f9fe0
    void Serialize(FArchive& ar) override;    // 824f9ff0
};

// a level that is on its way
class UPendingLevel : public ULevelBase, public FNetworkNotify {
    DECLARE_CLASS(UPendingLevel, ULevelBase, UObject, 0x1, "Engine", "Engine")

    UNetDriver* NetDriver; // 0x94
    UBOOL bSuccessfullyConnected; // 0x98, the server let the player in
    UBOOL bSentJoinRequest;       // 0x9c
    INT FilesNeeded;              // 0xa0
    FString Error;                // 0xa4

    void StaticConstructor();              // 824feb38
    void Serialize(FArchive& ar) override; // 824feb70
    void FinishDestroy() override;         // 824febd8
    virtual void Tick(FLOAT deltaTime) {}                 // 0xc8, 82482408
    virtual UNetDriver* GetDriver() { return nullptr; }   // 0xcc, 82790788
    virtual void SendJoin() {}                            // 0xd0, 82482408
    virtual UBOOL TrySkipFile() { return 0; }             // 0xd4, 82790788
};
class UNetPendingLevel : public UPendingLevel {
    DECLARE_CLASS(UNetPendingLevel, UPendingLevel, UObject, 0x8, "Engine", "Engine")

    void Connect(const FURL& url);                    // 824fed10
    void ReceiveNextFile(UNetConnection* connection); // 824ff878
    void Tick(FLOAT deltaTime) override;              // 824ff8d0
    UNetDriver* GetDriver() override { return NetDriver; } // 824fec98
    void SendJoin() override;                         // 824ff9c0
    UBOOL TrySkipFile() override;                     // 824ff478
    void NotifyReceivedText(UNetConnection* connection, const TCHAR* text) override; // 824fee48
    void NotifyReceivedFile(UNetConnection* connection, INT packageIndex, const TCHAR* error, UBOOL bSkipped) override; // 824ff4d8
};
