// connections: packets, their acknowledgement and how much may be sent.
#include "UnMisc.h"
#include "UnNavigation.h"
#include "UnNetwork.h"
#include "UnOutputDevices.h"

// a number that only its low bits came of, closest to a known one
static INT BestSignedDifference(INT value, INT reference, INT max) { return ((value - reference - max / 2) & (max - 1)) - max / 2; }
static INT MakeRelative(INT value, INT reference, INT max) { return reference + BestSignedDifference(value, reference, max); }

static INT NumBytes(INT bits) { return (bits + 7) >> 3; }

static FLOAT RandPercent() { return appRand() * (100.f / 32767.f); }

static DWORD WorstLoss(const UNetDriver* driver) { return std::max(driver->InPacketsLost, driver->OutPacketsLost); }

FInBunch::FInBunch(UNetConnection* connection)
    : Connection(connection)
{
    ArForceByteSwapping = connection->bForceByteSwapping;
}

FArchive& FInBunch::operator<<(UObject*& object)
{
    Connection->PackageMap->SerializeObject(*this, UObject::StaticClass(), object);
    return *this;
}

FArchive& FInBunch::operator<<(FName& name)
{
    Connection->PackageMap->SerializeName(*this, name);
    return *this;
}

// 82568bd0: the size leaves room for the headers of a packet and a bunch
FOutBunch::FOutBunch(UChannel* channel, BYTE bInClose)
    : FBitWriter(channel->Connection->MaxPacket * 8 - 0x51)
    , Channel(channel)
    , ChIndex(channel->ChIndex)
    , ChType(channel->ChType)
    , bClose(bInClose)
{
    ArForceByteSwapping = channel->Connection->bForceByteSwapping;
    // the last place in the queue is for closing
    if (channel->NumOutRec >= UChannel::RELIABLE_BUFFER - 1 + bClose)
        ArIsError = 1;
}

FArchive& FOutBunch::operator<<(UObject*& object)
{
    Channel->Connection->PackageMap->SerializeObject(*this, UObject::StaticClass(), object);
    return *this;
}

FArchive& FOutBunch::operator<<(FName& name)
{
    Channel->Connection->PackageMap->SerializeName(*this, name);
    return *this;
}

UNetConnection::UNetConnection()
    : URL(DefaultURL())
    , Out(0)
{
}

void UNetConnection::InitConnection(UNetDriver* driver, FSocket* socket, const sockaddr_in& remoteAddr, EConnectionState state,
    UBOOL bOpenedLocally, const FURL& url, INT maxPacket, INT packetOverhead)
{
    MaxPacket = maxPacket;
    PacketOverhead = packetOverhead;
    PacketSimulationSettings = Driver->PacketSimulationSettings;

    const UPlayer* const defaults = static_cast<UPlayer*>(UPlayer::StaticClass()->GetDefaultObject());
    CurrentNetSpeed = GetURLOption(URL, TEXT("LAN"), nullptr) ? defaults->ConfiguredLanSpeed : defaults->ConfiguredInternetSpeed;
    CurrentNetSpeed = CurrentNetSpeed ? std::max(CurrentNetSpeed, 1800) : 2600;

    UClass* const mapClass = GUseSeekFreePackageMap ? UPackageMapSeekFree::StaticClass() : UPackageMapLevel::StaticClass();
    UPackageMapLevel* const map = static_cast<UPackageMapLevel*>(UObject::StaticConstructObject(mapClass, this));
    map->Connection = this;
    PackageMap = map;
}

void UNetConnection::Close()
{
    if (!Driver)
        return;
    if (Channels[0])
        Channels[0]->Close();
    State = USOCK_Closed;
    FlushNet();
}

// takes the player of a connection out of the world. it does not close the connection a second time.
static void DestroyPlayer(UPlayer* connection)
{
    if (!GIsRunning || !connection->Actor)
        return;
    connection->Actor->Player = nullptr;
    if (GWorld)
        GWorld->DestroyActor(connection->Actor, 1);
    connection->Actor = nullptr;
}

void UNetConnection::CleanUp()
{
    for (INT i = 0; i < Children.Num(); i++)
        Children(i)->CleanUp();
    Children.Empty();
    Close();

    if (Driver) {
        if (Driver->ServerConnection)
            Driver->ServerConnection = nullptr;
        else
            for (INT i = 0; i < Driver->ClientConnections.Num(); i++)
                if (Driver->ClientConnections(i) == this)
                    Driver->ClientConnections.Remove(i--);
    }
    for (INT i = OpenChannels.Num() - 1; i >= 0; i--)
        if (OpenChannels(i))
            OpenChannels(i)->ConditionalCleanUp();
    PackageMap = nullptr;
    if (Download)
        Download->CleanUp();
    DestroyPlayer(this);
    Driver = nullptr;
}

void UChildConnection::CleanUp()
{
    DestroyPlayer(this);
    PackageMap = nullptr;
    Driver = nullptr;
}

void UNetConnection::FinishDestroy()
{
    if (!(ObjectFlags & RF_ClassDefaultObject))
        CleanUp();
    Super::FinishDestroy();
}

void UNetConnection::InitOut() { Out = FBitWriter(MaxPacket * 8); }

// 8243c8a0: the highest bit that is set ends the packet
void UNetConnection::ReceivedRawPacket(void* data, INT count)
{
    Driver->InBytes += PacketOverhead + count;
    Driver->InPackets++;
    if (count <= 0)
        return;
    const BYTE* const bytes = static_cast<const BYTE*>(data);
    const BYTE last = bytes[count - 1];
    if (!last)
        return;
    INT bits = count * 8 - 1;
    for (BYTE rest = last; !(rest & 0x80); rest <<= 1)
        bits--;
    FBitReader reader(bytes, bits);
    ReceivedPacket(reader);
}

INT UNetConnection::IsNetReady(UBOOL bSaturate)
{
    if (bSaturate)
        QueuedBytes = -Out.GetNumBytes();
    return QueuedBytes + Out.GetNumBytes() <= 0;
}

// 8243d8e0: starts a new packet when so many bits do not fit any more
void UNetConnection::PreSend(INT sizeBits)
{
    if (Out.GetNumBits() + sizeBits + 1 > MaxPacket * 8)
        FlushNet();
    if (Out.GetNumBits() == 0)
        Out.WriteInt(OutPacketId, MAX_PACKETID);
}

void UNetConnection::PurgeAcks()
{
    for (INT i = 0; i < ResendAcks.Num(); i++)
        SendAck(ResendAcks(i), 0);
    ResendAcks.Empty(32);
}

void UNetConnection::SendAck(INT ackPacketId, UBOOL bFirstTime)
{
    if (InternalAck)
        return;
    if (bFirstTime) {
        PurgeAcks();
        QueuedAcks.AddItem(ackPacketId);
    }
    PreSend(15);
    Out.WriteBit(1);
    Out.WriteInt(ackPacketId, MAX_PACKETID);
    AllowMerge = 0;
    if (Out.GetNumBits() == MaxPacket * 8)
        FlushNet();
}

INT UNetConnection::SendRawBunch(FOutBunch& bunch, UBOOL bAllowMerge)
{
    Driver->OutBunches++;
    TimeSensitive = 1;

    FBitWriter header(64);
    header.WriteBit(0);
    header.WriteBit(bunch.bOpen || bunch.bClose);
    if (bunch.bOpen || bunch.bClose) {
        header.WriteBit(bunch.bOpen);
        header.WriteBit(bunch.bClose);
    }
    header.WriteBit(bunch.bReliable);
    header.WriteInt(bunch.ChIndex, MAX_CHANNELS);
    if (bunch.bReliable)
        header.WriteInt(bunch.ChSequence, MAX_CHSEQUENCE);
    if (bunch.bReliable || bunch.bOpen)
        header.WriteInt(bunch.ChType, CHTYPE_MAX);
    header.WriteInt(bunch.GetNumBits(), MaxPacket * 8);

    PreSend(header.GetNumBits() + bunch.GetNumBits());
    AllowMerge = bAllowMerge;
    bunch.PacketId = OutPacketId;
    bunch.Time = Driver->Time;
    LastStart = FBitWriterMark(Out);
    Out.SerializeBits(header.Buffer.GetData(), header.GetNumBits());
    Out.SerializeBits(bunch.Buffer.GetData(), bunch.GetNumBits());
    if (Out.GetNumBits() == MaxPacket * 8)
        FlushNet();
    return bunch.PacketId;
}

// the first channel is for control, the others start behind it
UChannel* UNetConnection::CreateChannel(EChannelType type, UBOOL bOpenedLocally, INT chIndex)
{
    AssertValid();
    if (chIndex == -1) {
        chIndex = type != CHTYPE_Control;
        while (chIndex < MAX_CHANNELS && Channels[chIndex])
            chIndex++;
        if (chIndex == MAX_CHANNELS)
            return nullptr;
    }
    UChannel* const channel = static_cast<UChannel*>(UObject::StaticConstructObject(UChannel::ChannelClasses[type], UObject::GObjTransientPkg));
    channel->Init(this, chIndex, bOpenedLocally);
    Channels[chIndex] = channel;
    OpenChannels.AddItem(channel);
    return channel;
}

void UNetConnection::FlushNet()
{
    LastEnd = FBitWriterMark();
    TimeSensitive = 0;

    if (Out.GetNumBits() || Driver->Time - LastSendTime > Driver->KeepAliveTime) {
        if (Out.GetNumBits() == 0)
            PreSend(0);
        // ends the packet with a bit that is set and fills up the byte
        Out.WriteBit(1);
        while (Out.GetNumBits() & 7)
            Out.WriteBit(0);

        const FPacketSimulationSettings& simulation = PacketSimulationSettings;
        BYTE* const data = Out.Buffer.GetData();
        const INT size = Out.GetNumBytes();
        const auto delay = [&]() -> FDelayedPacket& {
            FDelayedPacket& packet = Delayed(Delayed.AddZeroed(1));
            packet.Data.AddZeroed(size);
            std::memcpy(packet.Data.GetData(), data, size);
            return packet;
        };
        if (simulation.PktOrder) {
            delay();
            for (INT i = Delayed.Num() - 1; i >= 0; i--) {
                if (appFrand() > 0.5f) {
                    if (!simulation.PktLoss || RandPercent() > simulation.PktLoss)
                        LowLevelSend(Delayed(i).Data.GetData(), Delayed(i).Data.Num());
                    Delayed.Remove(i);
                }
            }
        } else if (simulation.PktLag) {
            if (!simulation.PktLoss || RandPercent() > simulation.PktLoss)
                delay().SendTime = appSeconds() + (simulation.PktLag + 2.f * (appFrand() - 0.5f) * simulation.PktLagVariance) * 0.001;
        } else if (!simulation.PktLoss || RandPercent() >= simulation.PktLoss) {
            LowLevelSend(data, size);
            if (simulation.PktDup && RandPercent() < simulation.PktDup)
                LowLevelSend(data, size);
        }

        const INT index = OutPacketId & (PACKETS_KEPT - 1);
        OutLagPacketId[index] = OutPacketId;
        OutLagTime[index] = Driver->Time;
        OutPacketId++;
        Driver->OutPackets++;
        LastSendTime = Driver->Time;
        QueuedBytes += PacketOverhead + size;
        Driver->OutBytes += PacketOverhead + size;
        InitOut();
    }

    // these go out once more with the next packet
    for (INT i = 0; i < QueuedAcks.Num(); i++)
        ResendAcks.AddItem(QueuedAcks(i));
    QueuedAcks.Empty(32);
}

void UNetConnection::ReceivedPacket(FBitReader& reader)
{
    AssertValid();
    if (reader.ArIsError)
        return;
    LastReceiveTime = Driver->Time;

    const INT packetId = MakeRelative(reader.ReadInt(MAX_PACKETID), InPacketId, MAX_PACKETID);
    if (packetId > InPacketId) {
        Driver->InPacketsLost += packetId - InPacketId - 1;
        InPacketId = packetId;
    } else {
        Driver->InOutOfOrderPackets++;
    }

    while (!reader.AtEnd() && State != USOCK_Closed) {
        const BYTE bAck = reader.ReadBit();
        if (reader.ArIsError)
            break;
        if (bAck) {
            const INT ackPacketId = MakeRelative(reader.ReadInt(MAX_PACKETID), OutAckPacketId, MAX_PACKETID);
            if (reader.ArIsError)
                break;
            // the packets that were skipped are lost
            if (ackPacketId > OutAckPacketId) {
                for (INT lost = OutAckPacketId + 1; lost < ackPacketId; lost++, Driver->OutPacketsLost++) {
                    for (INT i = OpenChannels.Num() - 1; i >= 0; i--) {
                        UChannel* const channel = OpenChannels(i);
                        channel->ReceivedNak(lost);
                        if (channel->OpenPacketId == lost)
                            channel->ReceivedAcks();
                    }
                }
                OutAckPacketId = ackPacketId;
            }
            const INT index = ackPacketId & (PACKETS_KEPT - 1);
            if (OutLagPacketId[index] == ackPacketId) {
                LagAcc += static_cast<FLOAT>(Driver->Time - OutLagTime[index] - FrameTime * 0.5);
                LagCount++;
            }
            for (INT i = OpenChannels.Num() - 1; i >= 0; i--) {
                UChannel* const channel = OpenChannels(i);
                for (FOutBunch* bunch = channel->OutRec; bunch; bunch = bunch->Next) {
                    if (bunch->PacketId == ackPacketId) {
                        bunch->ReceivedAck = 1;
                        if (bunch->bOpen)
                            channel->OpenAcked = 1;
                    }
                }
                if (channel->OpenPacketId == ackPacketId)
                    channel->OpenAcked = 1;
                channel->ReceivedAcks();
            }
            continue;
        }

        FInBunch bunch(this);
        const BYTE bControl = reader.ReadBit();
        bunch.PacketId = packetId;
        bunch.bOpen = bControl ? reader.ReadBit() : 0;
        bunch.bClose = bControl ? reader.ReadBit() : 0;
        bunch.bReliable = reader.ReadBit();
        bunch.ChIndex = reader.ReadInt(MAX_CHANNELS);
        bunch.ChSequence = bunch.bReliable ? MakeRelative(reader.ReadInt(MAX_CHSEQUENCE), InReliable[bunch.ChIndex], MAX_CHSEQUENCE) : 0;
        bunch.ChType = bunch.bReliable || bunch.bOpen ? reader.ReadInt(CHTYPE_MAX) : CHTYPE_None;
        const INT bits = reader.ReadInt(MaxPacket * 8);
        // a packet that is not in order is not acknowledged beyond this point
        const auto giveUp = [&] { SendAck(packetId); };
        if (reader.ArIsError)
            return giveUp();
        bunch.Num = bits;
        bunch.Buffer.Empty();
        bunch.Buffer.AddZeroed(NumBytes(bits));
        reader.SerializeBits(bunch.Buffer.GetData(), bits);
        if (reader.ArIsError)
            return giveUp();

        // nothing but the control channel can come first
        if (!Channels[bunch.ChIndex] && !Channels[0] && (bunch.ChIndex != 0 || bunch.ChType != CHTYPE_Control))
            return giveUp();
        UChannel* channel = Channels[bunch.ChIndex];
        if (bunch.bReliable) {
            if (bunch.ChSequence <= InReliable[bunch.ChIndex])
                continue;
        } else if (!(bunch.bOpen && bunch.bClose) && (!channel || channel->OpenPacketId == -1)) {
            continue;
        }

        if (!channel) {
            if (bunch.ChType >= CHTYPE_MAX || !UChannel::ChannelClasses[bunch.ChType])
                return giveUp();
            channel = CreateChannel(static_cast<EChannelType>(bunch.ChType), 0, bunch.ChIndex);
            if (!Driver->Notify->NotifyAcceptingChannel(channel)) {
                FOutBunch closeBunch(channel, 1);
                closeBunch.bReliable = 1;
                channel->SendBunch(&closeBunch, 0);
                FlushNet();
                channel->ConditionalCleanUp();
                if (bunch.ChIndex == 0)
                    State = USOCK_Closed;
                continue;
            }
        }
        if (bunch.bOpen) {
            channel->OpenAcked = 1;
            channel->OpenPacketId = packetId;
        }
        channel->ReceivedRawBunch(bunch);
        Driver->InBunches++;
        // a server does not go on with a client that sends what it cannot read
        if (!Driver->ServerConnection && bunch.ArIsError)
            State = USOCK_Closed;
    }
    SendAck(packetId);
}

void UNetConnection::Tick()
{
    AssertValid();
    if (PacketSimulationSettings.PktLag) {
        for (INT i = 0; i < Delayed.Num(); i++) {
            if (Delayed(i).SendTime < appSeconds()) {
                LowLevelSend(Delayed(i).Data.GetData(), Delayed(i).Data.Num());
                Delayed.Remove(i--);
            }
        }
    }

    const DOUBLE now = appSeconds();
    FrameTime = now - LastTime;
    LastTime = now;
    CumulativeTime += FrameTime;
    CountedFrames++;
    if (CumulativeTime > 1.0) {
        AverageFrameTime = CumulativeTime / CountedFrames;
        CumulativeTime = 0.0;
        CountedFrames = 0;
    }

    if (InternalAck) {
        LastReceiveTime = Driver->Time;
        for (INT i = OpenChannels.Num() - 1; i >= 0; i--) {
            UChannel* const channel = OpenChannels(i);
            for (FOutBunch* bunch = channel->OutRec; bunch; bunch = bunch->Next)
                bunch->ReceivedAck = 1;
            channel->OpenAcked = 1;
            channel->ReceivedAcks();
        }
    }

    if (Driver->Time - StatUpdateTime > StatPeriod) {
        if (LagCount)
            AvgLag = LagAcc / LagCount;
        BestLag = AvgLag;
        if (Actor) {
            const FLOAT lost = WorstLoss(Driver) * 0.01f;
            if (Actor->myHUD) {
                const UBOOL bBad = lost * 1.2 + AvgLag > 0.8 || (1.f - lost) * CurrentNetSpeed < 2000.f;
                Actor->myHUD->bShowBadConnectionAlert = !InternalAck && ((bBad && ActorChannels.Find(Actor)) || Driver->InPackets <= 1);
            }
            if (Actor->PlayerReplicationInfo)
                Actor->PlayerReplicationInfo->PacketLoss = static_cast<BYTE>(WorstLoss(Driver));
        }
        LagAcc = 0.f;
        BestLagAcc = 9999.f;
        LagCount = 0;
        StatUpdateTime = Driver->Time;
    }

    const FLOAT deltaTime = static_cast<FLOAT>(Driver->Time - LastTickTime);
    LastTickTime = Driver->Time;

    FLOAT timeout = Driver->InitialConnectTimeout;
    if (State != USOCK_Pending && Actor) {
        if (Actor->bPendingDestroy)
            timeout = 2.f;
        else if (Actor->bShortConnectTimeOut)
            timeout = Driver->ConnectionTimeout;
    }
    if (Driver->Time - LastReceiveTime <= timeout) {
        for (INT i = OpenChannels.Num() - 1; i >= 0; i--)
            OpenChannels(i)->Tick();
        // the other end closed the control channel
        if (!Channels[0] && (OutReliable[0] || InReliable[0]))
            State = USOCK_Closed;
    } else {
        Close();
    }

    PurgeAcks();
    if (TimeSensitive || Driver->Time - LastSendTime > Driver->KeepAliveTime)
        FlushNet();
    if (Download)
        Download->Tick();

    // what the line can take in this time. at most two frames are saved up.
    const FLOAT deltaBytes = CurrentNetSpeed * deltaTime;
    QueuedBytes -= static_cast<INT>(deltaBytes);
    const FLOAT allowedLag = -(deltaBytes * 2.f);
    if (QueuedBytes < allowedLag)
        QueuedBytes = static_cast<INT>(allowedLag);
}

// gives a local player the controller that the server sent
static void TakeController(ULocalPlayer* player, APlayerController* pc, INT netSpeed)
{
    if (player->Actor) {
        player->Actor->Player = nullptr;
        GWorld->DestroyActor(player->Actor);
        player->Actor = nullptr;
    }
    player->CurrentNetSpeed = netSpeed;
    pc->Role = ROLE_AutonomousProxy;
    pc->SetPlayer(player);
}

void UNetConnection::HandleClientPlayer(APlayerController* pc)
{
    const UGameEngine* const engine = Cast<UGameEngine>(GEngine);
    ULocalPlayer* first = nullptr;
    for (INT i = 0; engine && i < engine->GamePlayers.Num() && !first; i++)
        first = engine->GamePlayers(i);

    TakeController(first, pc, CurrentNetSpeed);
    Actor = pc;
    State = USOCK_Open;
    // the others of this machine join now
    for (INT i = 0; engine && i < engine->GamePlayers.Num(); i++)
        if (engine->GamePlayers(i) && engine->GamePlayers(i) != first)
            engine->GamePlayers(i)->SendSplitJoin();
}

// 8243e6a8: the first local player whose controller belongs to no connection yet
void UChildConnection::HandleClientPlayer(APlayerController* pc)
{
    const UGameEngine* const engine = Cast<UGameEngine>(GEngine);
    for (INT i = 0; engine && i < engine->GamePlayers.Num(); i++) {
        ULocalPlayer* const player = engine->GamePlayers(i);
        if (!player)
            continue;
        UBOOL bTaken = player->Actor && Parent->Actor == player->Actor;
        for (INT j = 0; player->Actor && !bTaken && j < Parent->Children.Num(); j++)
            bTaken = Parent->Children(j)->Actor == player->Actor;
        if (!bTaken) {
            TakeController(player, pc, CurrentNetSpeed);
            Actor = pc;
            return;
        }
    }
}

void UNetConnection::SetActorDirty(AActor* actor)
{
    if (!Actor || State != USOCK_Open)
        return;
    if (UActorChannel** const channel = ActorChannels.Find(actor))
        (*channel)->bActorDirty = 1;
}

UBOOL UNetConnection::ClientHasInitializedLevelFor(const UObject* object) const
{
    for (; object; object = object->Outer) {
        const ULevel* const level = Cast<ULevel>(const_cast<UObject*>(object));
        if (level)
            return level == GWorld->PersistentLevel || ClientVisibleLevelNames.FindItem(level->GetOutermost()->GetFName()) != -1;
    }
    return 1;
}

UBOOL UNetConnection::ShouldReplicateVoicePacketFrom(const FUniqueNetId& sender) const
{
    if (!Actor)
        return 1;
    UBOOL bMuted = 0;
    for (INT i = 0; i < Actor->VoicePacketFilter.Num() && !bMuted; i++)
        bMuted = std::memcmp(&Actor->VoicePacketFilter(i), &sender, sizeof(sender)) == 0;
    if (!bMuted)
        return 1;
    // the packet goes to the whole machine
    for (INT i = 0; i < Children.Num(); i++)
        if (Children(i)->ShouldReplicateVoicePacketFrom(sender))
            return 1;
    return 0;
}

// 824fac80: channels of a second player belong to the connection of its machine
void UChannel::Init(UNetConnection* connection, INT chIndex, UBOOL bOpenedLocally)
{
    UNetConnection* const child = connection->GetUChildConnection();
    Connection = child ? static_cast<UChildConnection*>(child)->Parent : connection;
    ChIndex = chIndex;
    OpenedLocally = bOpenedLocally;
    OpenPacketId = -1;
    NegotiatedVer = connection->NegotiatedVer;
}
