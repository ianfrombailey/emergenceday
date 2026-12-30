// games on the local network: a search is sent to everyone, each host answers with the settings of its game.
#include "UnLiveBeacon.h"
#include "UnUI.h"

#include <arpa/inet.h>

UBOOL FLiveBeacon::Init(INT port)
{
    BroadcastAddress.sin_family = AF_INET;
    BroadcastAddress.sin_port = htons(static_cast<WORD>(port));
    BroadcastAddress.sin_addr.s_addr = INADDR_BROADCAST;
    ListenAddress.sin_family = AF_INET;
    ListenAddress.sin_port = htons(static_cast<WORD>(port));
    ListenAddress.sin_addr.s_addr = INADDR_ANY;
    Socket = GSocketSubsystem->CreateDGramSocket();
    if (!Socket)
        return 0;
    Socket->SetReuseAddr(1);
    Socket->SetNonBlocking(1);
    Socket->SetRecvErr(1);
    return Socket->Bind(ListenAddress) && Socket->SetBroadcast(1);
}

UBOOL FLiveBeacon::Send(const BYTE* data, INT count)
{
    INT sent = 0;
    // (no socket where there is no network)
    return Socket && Socket->SendTo(data, count, sent, BroadcastAddress) && sent == count;
}

INT FLiveBeacon::Receive(BYTE* data, INT size)
{
    INT count = 0;
    sockaddr_in from = {};
    if (Socket)
        Socket->RecvFrom(data, size, count, from);
    return count;
}

void CloseBeacon(UOnlineSubsystemLive* live)
{
    live->SystemLinkState = SLS_NotUsingSystemLink;
    delete GetBeacon(live);
    live->SysLinkSocket = nullptr;
}

// 824a9870
static void WriteGameSettings(TLivePacketWriter<512>& packet, const UOnlineGameSettings* settings)
{
    packet.WriteInt(settings->NumOpenPublicConnections);
    packet.WriteInt(settings->NumOpenPrivateConnections);
    packet.WriteInt(settings->NumPublicConnections);
    packet.WriteInt(settings->NumPrivateConnections);
    packet.WriteByte(settings->bShouldAdvertise);
    packet.WriteByte(settings->bIsLanMatch);
    packet.WriteByte(settings->bUsesStats);
    packet.WriteByte(settings->bAllowJoinInProgress);
    packet.WriteByte(settings->bAllowInvites);
    packet.WriteByte(settings->bUsesPresence);
    packet.WriteByte(settings->bAllowJoinViaPresence);
    packet.WriteByte(settings->bUsesArbitration);
    packet.WriteId(settings->OwningPlayerId);
    packet.WriteString(settings->OwningPlayerName);
    packet.WriteInt(settings->LocalizedSettings.Num());
    for (INT i = 0; i < settings->LocalizedSettings.Num(); i++) {
        packet.WriteInt(settings->LocalizedSettings(i).Id);
        packet.WriteInt(settings->LocalizedSettings(i).ValueIndex);
    }
    packet.WriteInt(settings->Properties.Num());
    for (INT i = 0; i < settings->Properties.Num(); i++) {
        packet.WriteInt(settings->Properties(i).PropertyId);
        packet.WriteValue(settings->Properties(i).Data);
    }
}

// 824a9c68
static void ReadGameSettings(FLivePacketReader& packet, UOnlineGameSettings* settings)
{
    settings->NumOpenPublicConnections = packet.ReadInt();
    settings->NumOpenPrivateConnections = packet.ReadInt();
    settings->NumPublicConnections = packet.ReadInt();
    settings->NumPrivateConnections = packet.ReadInt();
    settings->bShouldAdvertise = packet.ReadByte() == 1;
    settings->bIsLanMatch = packet.ReadByte() == 1;
    settings->bUsesStats = packet.ReadByte() == 1;
    settings->bAllowJoinInProgress = packet.ReadByte() == 1;
    settings->bAllowInvites = packet.ReadByte() == 1;
    settings->bUsesPresence = packet.ReadByte() == 1;
    settings->bAllowJoinViaPresence = packet.ReadByte() == 1;
    settings->bUsesArbitration = packet.ReadByte() == 1;
    packet.ReadId(settings->OwningPlayerId);
    packet.ReadString(settings->OwningPlayerName);
    settings->LocalizedSettings.Empty();
    settings->LocalizedSettings.AddZeroed(packet.ReadCount());
    for (INT i = 0; i < settings->LocalizedSettings.Num(); i++) {
        settings->LocalizedSettings(i).Id = packet.ReadInt();
        settings->LocalizedSettings(i).ValueIndex = packet.ReadInt();
    }
    settings->Properties.Empty();
    settings->Properties.AddZeroed(packet.ReadCount());
    for (INT i = 0; i < settings->Properties.Num(); i++)
        packet.ReadProperty(settings->Properties(i));
}

constexpr INT QUERY_Size = 10;
constexpr INT REPLY_HeaderSize = 11;

// 824a9570
static void ParsePacket(UOnlineSubsystemLive* live, const BYTE* data, INT count)
{
    if (live->SystemLinkState == SLS_Hosting) {
        if (live->GameSettings->NumOpenPublicConnections <= 0 || count != QUERY_Size || data[0] != 'S' || data[1] != 'Q')
            return;
        const FLiveHostInfo& info = GetSession(live)->Info;
        TLivePacketWriter<512> packet;
        packet.WriteByte(2);
        packet.WriteByte('S');
        packet.WriteByte('R');
        packet.WriteBytes(data + 2, 8);
        packet.WriteBytes(&info.Address, sizeof(info.Address));
        packet.WriteBytes(&info.SessionId, sizeof(info.SessionId));
        packet.WriteBytes(&info.Key, sizeof(info.Key));
        WriteGameSettings(packet, live->GameSettings);
        GetBeacon(live)->Send(packet.Data, packet.NumBytes);
        return;
    }
    if (live->SystemLinkState != SLS_Searching || count < REPLY_HeaderSize || data[0] != 2 || data[1] != 'S' || data[2] != 'R'
        || memcmp(data + 3, live->SystemLinkNonce, sizeof(live->SystemLinkNonce)) != 0)
        return;
    UOnlineGameSearch* const search = live->GameSearch;
    auto* const settings = static_cast<UOnlineGameSettings*>(
        UObject::StaticConstructObject(search->GameSettingsClass, UObject::GObjTransientPkg));
    if (!settings)
        return;
    FOnlineGameSearchResult& result = search->Results(search->Results.AddZeroed());
    result.GameSettings = settings;
    auto* const info = new FLiveHostInfo();
    result.PlatformData = info;
    FLivePacketReader reader(data, count, REPLY_HeaderSize);
    reader.ReadBytes(&info->Address, sizeof(info->Address));
    reader.ReadBytes(&info->SessionId, sizeof(info->SessionId));
    reader.ReadBytes(&info->Key, sizeof(info->Key));
    ReadGameSettings(reader, settings);
    if (IsDelegateSet(live->__OnFindOnlineGamesComplete__Delegate))
        SendResult(live, live->__OnFindOnlineGamesComplete__Delegate, 1, ONLINESUBSYSTEMLIVE_OnFindOnlineGamesComplete);
}

void TickBeacon(UOnlineSubsystemLive* live, FLOAT deltaTime)
{
    if (live->SystemLinkState == SLS_NotUsingSystemLink || !live->SysLinkSocket)
        return;
    BYTE packet[512];
    for (INT count; (count = GetBeacon(live)->Receive(packet, sizeof(packet))) > 0;) {
        ParsePacket(live, packet, count);
        live->SystemLinkQueryTimeLeft = live->SystemLinkQueryTimeout;
    }
    if (live->SystemLinkState != SLS_Searching)
        return;
    live->SystemLinkQueryTimeLeft -= deltaTime;
    if (live->SystemLinkQueryTimeLeft > 0.f)
        return;
    SendResult(live, live->__OnFindOnlineGamesComplete__Delegate, 1, ONLINESUBSYSTEMLIVE_OnFindOnlineGamesComplete);
    live->SystemLinkState = SLS_NotUsingSystemLink;
    if (live->GameSearch)
        live->GameSearch->bIsSearchInProgress = 0;
}
