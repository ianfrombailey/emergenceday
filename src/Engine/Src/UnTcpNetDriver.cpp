// the driver that sends the game's packets over udp.
#include "UnTcpNet.h"
#include "UnMisc.h"
#include "UnOutputDevices.h"
#include "UnParse.h"
#include "UnProp.h"

#include <arpa/inet.h>

IMPLEMENT_CLASS(UTcpipConnection)
IMPLEMENT_CLASS(UTcpNetDriver)

static constexpr const TCHAR* SOCKET_ApiName = TEXT("XeWinSock");

static FString AddressText(const sockaddr_in& address)
{
    const DWORD host = ntohl(address.sin_addr.s_addr);
    return Printf(TEXT("%i.%i.%i.%i"), host >> 24, (host >> 16) & 0xff, (host >> 8) & 0xff, host & 0xff);
}

// 824b2980: any address of this machine will do when it has one
static sockaddr_in GetLocalBindAddr(FOutputDevice& ar)
{
    sockaddr_in address{.sin_family = AF_INET};
    if (GSocketSubsystem->GetLocalHostAddr(ar, address) == 1) {
        address.sin_addr.s_addr = INADDR_ANY;
        address.sin_port = 0;
    }
    return address;
}

// 827d9190: false when the text is a name
static UBOOL ParseAddress(const TCHAR* text, in_addr& address)
{
    char ansi[128];
    INT length = 0;
    for (; text[length] && length < 127; length++)
        ansi[length] = static_cast<char>(text[length]);
    ansi[length] = 0;
    const in_addr_t value = inet_addr(ansi);
    if (value == INADDR_NONE)
        return 0;
    address.s_addr = value;
    return 1;
}

// 825a2168
void UTcpipConnection::InitConnection(UNetDriver* driver, FSocket* socket, const sockaddr_in& remoteAddr, EConnectionState state,
    UBOOL bOpenedLocally, const FURL& url, INT maxPacket, INT packetOverhead)
{
    Driver = driver;
    StatUpdateTime = LastReceiveTime = LastSendTime = LastTickTime = Driver->Time;
    RemoteAddr = remoteAddr;
    URL = url;
    OpenedLocally = bOpenedLocally;
    if (!OpenedLocally)
        URL.Host = AddressText(RemoteAddr);
    Socket = socket;
    State = state;
    ResolveInfo = nullptr;
    Super::InitConnection(driver, socket, remoteAddr, state, bOpenedLocally, url, maxPacket ? maxPacket : MAX_PacketSize,
        packetOverhead ? packetOverhead : UDP_HeaderSize);
    InitOut();
    if (OpenedLocally && !ParseAddress(*url.Host, RemoteAddr.sin_addr))
        ResolveInfo = FResolveInfo::Start(*url.Host);
}

// 825a23e0: what is sent while the name of the server is looked up is lost
void UTcpipConnection::LowLevelSend(void* data, INT count)
{
    if (ResolveInfo) {
        if (!ResolveInfo->IsComplete())
            return;
        const UBOOL bFailed = ResolveInfo->GetError() != nullptr;
        if (bFailed)
            Driver->ServerConnection->State = USOCK_Closed;
        else
            RemoteAddr.sin_addr = ResolveInfo->GetResolvedAddress();
        delete ResolveInfo;
        ResolveInfo = nullptr;
        if (bFailed)
            return;
    }
    INT bytesSent = 0;
    Driver->SendCycles -= static_cast<DWORD>(appCycles());
    Socket->SendTo(data, count, bytesSent, RemoteAddr);
    Driver->SendCycles += static_cast<DWORD>(appCycles());
}

// 825a24f8
FString UTcpipConnection::LowLevelGetRemoteAddress()
{
    return Printf(TEXT("%s:%i"), *AddressText(RemoteAddr), ntohs(RemoteAddr.sin_port));
}

// 825a2548
FString UTcpipConnection::LowLevelDescribe()
{
    const TCHAR* const state = State == USOCK_Pending ? TEXT("Pending")
        : State == USOCK_Open                         ? TEXT("Open")
        : State == USOCK_Closed                       ? TEXT("Closed")
                                                      : TEXT("Invalid");
    return Printf(TEXT("%s %s state: %s"), *URL.Host, *LowLevelGetRemoteAddress(), state);
}

// 825a2688
UBOOL UTcpNetDriver::InitConnect(FNetworkNotify* notify, FURL& url, FString& error)
{
    InitConnectionClass();
    Notify = notify;
    if (!InitBase(1, notify, url, error))
        return 0;
    sockaddr_in address{.sin_family = AF_INET};
    address.sin_port = htons(static_cast<WORD>(url.Port));
    ServerConnection = static_cast<UNetConnection*>(StaticConstructObject(NetConnectionClass, GObjTransientPkg));
    ServerConnection->InitConnection(this, Socket, address, USOCK_Pending, 1, url);
    ServerConnection->CreateChannel(CHTYPE_Control, 1, 0);
    return 1;
}

// 825a2798
UBOOL UTcpNetDriver::InitListen(FNetworkNotify* notify, FURL& url, FString& error)
{
    InitConnectionClass();
    Notify = notify;
    if (!InitBase(0, notify, url, error))
        return 0;
    url.Host = AddressText(LocalAddr);
    url.Port = ntohs(LocalAddr.sin_port);
    return 1;
}

UTcpipConnection* UTcpNetDriver::FindConnection(const sockaddr_in& address) const
{
    UTcpipConnection* const server = static_cast<UTcpipConnection*>(ServerConnection);
    if (server && server->IsFrom(address))
        return server;
    for (INT i = 0; i < ClientConnections.Num(); i++) {
        UTcpipConnection* const client = static_cast<UTcpipConnection*>(ClientConnections(i));
        if (client->IsFrom(address))
            return client;
    }
    return nullptr;
}

// 825a2838
void UTcpNetDriver::TickDispatch(FLOAT deltaTime)
{
    Super::TickDispatch(deltaTime);
    for (;;) {
        BYTE data[576];
        sockaddr_in from{};
        INT count = 0;
        RecvCycles -= static_cast<DWORD>(appCycles());
        const UBOOL bReceived = Socket->RecvFrom(data, sizeof(data), count, from);
        RecvCycles += static_cast<DWORD>(appCycles());
        // a reset says that the port of a machine we sent to is closed
        if (!bReceived && GSocketSubsystem->GetLastErrorCode() != SE_ECONNRESET)
            return;

        UNetConnection* connection = FindConnection(from);
        if (!bReceived) {
            if (connection && connection != ServerConnection && (connection->State != USOCK_Open || !AllowPlayerPortUnreach))
                connection->CleanUp();
            continue;
        }
        if (!connection) {
            if (Notify->NotifyAcceptingConnection() != 1)
                continue;
            connection = static_cast<UNetConnection*>(StaticConstructObject(NetConnectionClass, GObjTransientPkg));
            connection->InitConnection(this, Socket, from, USOCK_Open, 0, DefaultURL());
            Notify->NotifyAcceptedConnection(connection);
            ClientConnections.AddItem(connection);
        }
        connection->ReceivedRawPacket(data, count);
    }
}

// 825a2b30
FString UTcpNetDriver::LowLevelGetNetworkNumber() { return AddressText(LocalAddr); }

// 825a2b80
void UTcpNetDriver::LowLevelDestroy()
{
    if (Socket && !(ObjectFlags & RF_ClassDefaultObject)) {
        Socket->Close();
        Socket = nullptr;
    }
}

// 825a2be0
UBOOL UTcpNetDriver::InitBase(UBOOL bConnect, FNetworkNotify* notify, FURL& url, FString& error)
{
    Socket = GSocketSubsystem->CreateDGramSocket();
    if (!Socket) {
        error = Printf(TEXT("WinSock: socket failed (%i)"), GSocketSubsystem->GetLastErrorCode());
        return 0;
    }
    if (!GSocketSubsystem->RequiresChatDataBeSeparate() && !Socket->SetBroadcast(1)) {
        error = Printf(TEXT("%s: setsockopt SO_BROADCAST failed (%i)"), SOCKET_ApiName, GSocketSubsystem->GetLastErrorCode());
        return 0;
    }
    Socket->SetReuseAddr(1);
    Socket->SetRecvErr(1);
    INT receiveSize = bConnect ? 0x8000 : 0x20000;
    INT sendSize = receiveSize;
    Socket->SetReceiveBufferSize(receiveSize, receiveSize);
    Socket->SetSendBufferSize(sendSize, sendSize);

    LocalAddr.sin_addr = GetLocalBindAddr(*GLog).sin_addr;
    LocalAddr.sin_port = 0;
    // a port of the command line is the only one that will do, else the next ones are tried
    UBOOL bPortIsFixed = 0;
    if (!bConnect) {
        bPortIsFixed = Parse(GCmdLine, TEXT("PORT="), url.Port);
        LocalAddr.sin_port = htons(static_cast<WORD>(url.Port));
    }
    const WORD firstPort = ntohs(LocalAddr.sin_port);
    for (INT tries = bPortIsFixed ? 1 : 20; tries > 0; tries--) {
        const WORD port = ntohs(LocalAddr.sin_port);
        if (Socket->Bind(LocalAddr) == 1) {
            if (!port && !Socket->GetPortNo())
                break;
            if (Socket->SetNonBlocking(1))
                return 1;
            error = Printf(TEXT("%s: SetNonBlocking failed (%i)"), SOCKET_ApiName, GSocketSubsystem->GetLastErrorCode());
            return 0;
        }
        if (!port)
            break;
        LocalAddr.sin_port = htons(port + 1);
    }
    error = Printf(TEXT("%s: binding to port %i failed (%i)"), SOCKET_ApiName, firstPort, GSocketSubsystem->GetLastErrorCode());
    return 0;
}

// 825a2f38
void UTcpNetDriver::StaticConstructor()
{
    const auto add = [this](const TCHAR* name, const UBOOL& member) {
        UProperty::NewNative<UBoolProperty>(Class, name, OffsetIn(this, &member), CPF_Config, TEXT("Client"))->BitMask = 1;
    };
    add(TEXT("AllowPlayerPortUnreach"), AllowPlayerPortUnreach);
    add(TEXT("LogPortUnreach"), LogPortUnreach);
}
