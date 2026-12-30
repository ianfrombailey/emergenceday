// the console's driver. voice is not encrypted there: it goes behind the encrypted data of a packet.
#include "UnMisc.h"
#include "UnTcpNet.h"

#include <cstring>

IMPLEMENT_CLASS(UIpNetDriverXe)
IMPLEMENT_CLASS(UIpConnectionXe)

FVoiceData GVoiceData;

// 825a7360
TArray<FVoicePacket*>* FVoiceData::FindQueue(const UNetConnection* connection)
{
    for (INT i = 0; i < Queues.Num(); i++)
        if (Queues(i).Connection == connection)
            return &Queues(i).Packets;
    return nullptr;
}

// 825a73b8
void FVoiceData::RemoveQueue(const UNetConnection* connection)
{
    for (INT i = 0; i < Queues.Num(); i++) {
        if (Queues(i).Connection != connection)
            continue;
        TArray<FVoicePacket*>& packets = Queues(i).Packets;
        for (INT j = 0; j < packets.Num(); j++)
            packets(j)->Release();
        Queues.Remove(i);
        return;
    }
}

static BYTE* WriteVoicePacket(BYTE* to, const FVoicePacket& packet)
{
    std::memcpy(to, &packet.Sender, sizeof(packet.Sender));
    std::memcpy(to + sizeof(packet.Sender), &packet.Length, sizeof(packet.Length));
    std::memcpy(to + FVoicePacket::HEADER_SIZE, packet.Data, packet.Length);
    return to + FVoicePacket::HEADER_SIZE + packet.Length;
}

// 825a7980
void UIpConnectionXe::StaticConstructor()
{
    UNetConnection::StaticConstructor();
    Class->EmitObjectReference(OffsetIn(this, &XeDriver));
}

// 825a79c8
void UIpConnectionXe::InitConnection(UNetDriver* driver, FSocket* socket, const sockaddr_in& remoteAddr, EConnectionState state,
    UBOOL bOpenedLocally, const FURL& url, INT maxPacket, INT packetOverhead)
{
    bUsesVDP = GSocketSubsystem->RequiresChatDataBeSeparate();
    bIsServer = driver->ServerConnection == nullptr;
    bHasSocketError = 0;
    XeDriver = driver->IsA(UIpNetDriverXe::StaticClass()) ? static_cast<UIpNetDriverXe*>(driver) : nullptr;
    if (bIsServer && !GVoiceData.FindQueue(this))
        GVoiceData.Queues(GVoiceData.Queues.AddZeroed()).Connection = this;
    Super::InitConnection(driver, socket, remoteAddr, state, bOpenedLocally, url,
        maxPacket ? maxPacket : MAX_PacketSize - INT(sizeof(DataLength)), packetOverhead);
}

// 825a7b18
void UIpConnectionXe::CleanUp()
{
    if (bIsServer)
        GVoiceData.RemoveQueue(this);
    Super::CleanUp();
}

// 825a7da8
UBOOL UIpConnectionXe::AppendLocalVoice(BYTE* data, DWORD room, DWORD first, DWORD end, WORD& written, DWORD& next)
{
    written = 0;
    for (next = first; next < end; next++) {
        FVoicePacket& packet = GVoiceData.LocalPackets[next];
        if (!packet.Length)
            continue;
        const DWORD total = written + FVoicePacket::HEADER_SIZE + packet.Length;
        if (room < total)
            return 0;
        data = WriteVoicePacket(data, packet);
        written = static_cast<WORD>(total);
        packet.Length = 0;
    }
    return 1;
}

// 825a7e80
UBOOL UIpConnectionXe::AppendQueuedVoice(BYTE* data, DWORD room, WORD& written)
{
    written = 0;
    TArray<FVoicePacket*>* const queue = GVoiceData.FindQueue(this);
    while (queue && queue->Num()) {
        FVoicePacket* const packet = (*queue)(0);
        const DWORD total = written + FVoicePacket::HEADER_SIZE + packet->Length;
        if (room < total)
            return 0;
        data = WriteVoicePacket(data, *packet);
        written = static_cast<WORD>(total);
        queue->Remove(0);
        packet->Release();
    }
    return 1;
}

static UBOOL IsConnectionGone(INT error)
{
    return error == SE_ENETUNREACH || error == SE_ECONNABORTED || error == SE_ECONNRESET || error == SE_ETIMEDOUT
        || error == SE_EHOSTUNREACH;
}

// 825a7b68
void UIpConnectionXe::LowLevelSend(void* data, INT count)
{
    constexpr INT MIN_VoiceRoom = 0x70;
    if (bHasSocketError)
        return;
    if (bUsesVDP != 1) {
        Super::LowLevelSend(data, count);
        return;
    }
    DataLength = static_cast<WORD>(count);
    std::memcpy(Payload, data, count);
    WORD size = static_cast<WORD>(count + sizeof(DataLength));
    BYTE* const voice = Payload + count;
    const INT room = INT(sizeof(Payload)) - count;
    if (room <= MIN_VoiceRoom) {
        Super::LowLevelSend(&DataLength, size);
        return;
    }
    WORD written = 0;
    if (bIsServer) {
        AppendQueuedVoice(voice, room, written);
        size += written;
    } else {
        // the one who had no room last time comes first
        const DWORD first = GVoiceData.NextToSend;
        DWORD next = first;
        const UBOOL bAllFit = AppendLocalVoice(voice, room, first, FVoiceData::MAX_LOCAL, written, next);
        size += written;
        if (bAllFit) {
            const WORD before = written;
            AppendLocalVoice(voice + before, room - before, 0, first, written, next);
            size += written;
        }
        GVoiceData.NextToSend = next;
    }
    INT bytesSent = 0;
    if (Socket->SendTo(&DataLength, size, bytesSent, RemoteAddr) || !IsConnectionGone(GSocketSubsystem->GetLastErrorCode()))
        return;
    bHasSocketError = 1;
    if (!bIsServer && GEngine->GamePlayers.Num() && GEngine->GamePlayers(0) && GEngine->GamePlayers(0)->Actor)
        GEngine->GamePlayers(0)->Actor->eventNotifyConnectionLost();
    State = USOCK_Closed;
}

// 825a7fb0
void UIpConnectionXe::ReceivedRawPacket(void* data, INT count)
{
    if (bUsesVDP != 1) {
        Super::ReceivedRawPacket(data, count);
        return;
    }
    BYTE* const bytes = static_cast<BYTE*>(data);
    WORD length = 0;
    std::memcpy(&length, bytes, sizeof(length));
    BYTE* const payload = bytes + sizeof(length);
    INT left = count - INT(sizeof(length)) - length;
    if (left < 0)
        return;
    if (left > 0) {
        const BYTE* from = payload + length;
        while (left >= FVoicePacket::HEADER_SIZE) {
            // the length comes from another machine
            WORD spoken = 0;
            std::memcpy(&spoken, from + sizeof(FVoicePacket::Sender), sizeof(spoken));
            if (spoken > sizeof(FVoicePacket::Data) || spoken > left - FVoicePacket::HEADER_SIZE)
                break;
            FVoicePacket* const packet = new FVoicePacket;
            std::memcpy(&packet->Sender, from, sizeof(packet->Sender));
            packet->Length = spoken;
            std::memcpy(packet->Data, from + FVoicePacket::HEADER_SIZE, packet->Length);
            const INT size = FVoicePacket::HEADER_SIZE + packet->Length;
            from += size;
            left -= size;
            GVoiceData.RemotePackets.AddItem(packet);
            if (bIsServer)
                XeDriver->QueueVoice(packet, this);
        }
        if (!length)
            return;
    }
    Super::ReceivedRawPacket(payload, length);
}

// 825a8140
void UIpNetDriverXe::QueueVoice(FVoicePacket* packet, const UNetConnection* from)
{
    FUniqueNetId sender;
    std::memcpy(&sender, &packet->Sender, sizeof(packet->Sender));
    for (INT i = 0; i < ClientConnections.Num(); i++) {
        UNetConnection* const connection = ClientConnections(i);
        if (connection == from)
            continue;
        TArray<FVoicePacket*>* const queue = GVoiceData.FindQueue(connection);
        if (!queue || !connection->ShouldReplicateVoicePacketFrom(sender))
            continue;
        queue->AddItem(packet);
        packet->AddRef();
    }
}

// 825a81f8: what the players of the server say goes to all others
void UIpNetDriverXe::TickFlush()
{
    if (!ServerConnection)
        for (FVoicePacket& said : GVoiceData.LocalPackets) {
            if (!said.Length)
                continue;
            FVoicePacket* const packet = new FVoicePacket;
            packet->Sender = said.Sender;
            packet->Length = said.Length;
            std::memcpy(packet->Data, said.Data, said.Length);
            QueueVoice(packet, nullptr);
            packet->Release();
            said.Length = 0;
        }
    Super::TickFlush();
}
