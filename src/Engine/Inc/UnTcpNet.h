// the driver that sends the game's packets over udp, and the console's version that puts voice behind them.
#pragma once

#include "UnNetwork.h"
#include "UnSocket.h"

// error numbers of the console's sockets
enum ESocketError {
    SE_ENETUNREACH = 10051,
    SE_ECONNABORTED = 10053,
    SE_ECONNRESET = 10054,
    SE_EWOULDBLOCK = 10035,
    SE_ETIMEDOUT = 10060,
    SE_EHOSTUNREACH = 10065,
};

class UTcpipConnection : public UNetConnection {
    DECLARE_CLASS(UTcpipConnection, UNetConnection, UObject, 0xc, "IpDrv", "Engine")

    static constexpr INT UDP_HeaderSize = 32;
    static constexpr INT MAX_PacketSize = 512;

    sockaddr_in RemoteAddr{.sin_family = AF_INET}; // 0x4f58
    FSocket* Socket;                               // 0x4f68
    UBOOL OpenedLocally;                           // 0x4f6c
    FResolveInfo* ResolveInfo;                     // 0x4f70, the look up of the server's name while it runs

    void InitConnection(UNetDriver* driver, FSocket* socket, const sockaddr_in& remoteAddr, EConnectionState state,
        UBOOL bOpenedLocally, const FURL& url, INT maxPacket = 0, INT packetOverhead = 0) override; // 825a2168
    void LowLevelSend(void* data, INT count) override; // 825a23e0
    FString LowLevelGetRemoteAddress() override;       // 825a24f8
    FString LowLevelDescribe() override;               // 825a2548

    UBOOL IsFrom(const sockaddr_in& address) const
    {
        return RemoteAddr.sin_addr.s_addr == address.sin_addr.s_addr && RemoteAddr.sin_port == address.sin_port
            && RemoteAddr.sin_family == address.sin_family;
    }
};

class UTcpNetDriver : public UNetDriver {
    DECLARE_CLASS(UTcpNetDriver, UNetDriver, UObject, 0xc, "IpDrv", "Engine")

    UBOOL AllowPlayerPortUnreach;               // 0x12c, a player whose port is gone stays
    UBOOL LogPortUnreach;                       // 0x130
    sockaddr_in LocalAddr{.sin_family = AF_INET}; // 0x134
    FSocket* Socket;                            // 0x144

    void StaticConstructor(); // 825a2f38
    UBOOL InitConnect(FNetworkNotify* notify, FURL& url, FString& error) override; // 825a2688
    UBOOL InitListen(FNetworkNotify* notify, FURL& url, FString& error) override;  // 825a2798
    void TickDispatch(FLOAT deltaTime) override;                                   // 825a2838
    void LowLevelDestroy() override;                                               // 825a2b80
    FString LowLevelGetNetworkNumber() override;                                    // 0xd4, 825a2b30

private:
    UBOOL InitBase(UBOOL bConnect, FNetworkNotify* notify, FURL& url, FString& error); // 825a2be0
    UTcpipConnection* FindConnection(const sockaddr_in& address) const;
};

// what one player said in a moment (0x70 bytes)
struct FVoicePacket {
    static constexpr INT HEADER_SIZE = 10; // sender and length

    QWORD Sender = 0;     // 0x00
    BYTE Data[100];       // 0x08
    WORD Length = 0;      // 0x6c
    BYTE RefCount = 1;    // 0x6e
    BYTE bIsCounted = 1;  // 0x6f, off for those that are part of a list

    void AddRef() { RefCount += bIsCounted; }
    void Release()
    {
        if (bIsCounted && !--RefCount)
            delete this;
    }
};

// voice on its way: what the players here said, what came in, and what the server still has to pass on
struct FVoiceData {
    static constexpr DWORD MAX_LOCAL = 4;
    struct FQueue {
        UNetConnection* Connection = nullptr; // 0x0
        TArray<FVoicePacket*> Packets;        // 0x4
    };

    FVoicePacket LocalPackets[MAX_LOCAL]; // 0x000, by controller. a length of 0 means nothing was said
    DWORD NextToSend = 0;                 // 0x1c0
    TArray<FVoicePacket*> RemotePackets;  // 0x1c4
    TArray<FQueue> Queues;                // 0x1d0

    TArray<FVoicePacket*>* FindQueue(const UNetConnection* connection); // 825a7360
    void RemoveQueue(const UNetConnection* connection);                 // 825a73b8
};
extern FVoiceData GVoiceData; // 82c0dbb0

// the console encrypts all but the voice, so a packet starts with the length of the encrypted part
class UIpConnectionXe : public UTcpipConnection {
    DECLARE_CLASS(UIpConnectionXe, UTcpipConnection, UObject, 0xc, "XeDrv", "Engine")

    class UIpNetDriverXe* XeDriver; // 0x4f74
    UBOOL bUsesVDP;                 // 0x4f78, voice goes behind the data of a packet
    WORD DataLength;                // 0x4f7c, the start of the packet that is sent
    BYTE Payload[510];              // 0x4f7e
    UBOOL bIsServer;                // 0x517c
    UBOOL bHasSocketError;          // 0x5180, nothing is sent any more

    void StaticConstructor(); // 825a7980
    void InitConnection(UNetDriver* driver, FSocket* socket, const sockaddr_in& remoteAddr, EConnectionState state,
        UBOOL bOpenedLocally, const FURL& url, INT maxPacket = 0, INT packetOverhead = 0) override; // 825a79c8
    void LowLevelSend(void* data, INT count) override;      // 825a7b68
    void ReceivedRawPacket(void* data, INT count) override; // 825a7fb0
    void CleanUp() override;                                // 825a7b18

private:
    // both return 0 when there was more than room
    UBOOL AppendLocalVoice(BYTE* data, DWORD room, DWORD first, DWORD end, WORD& written, DWORD& next); // 825a7da8
    UBOOL AppendQueuedVoice(BYTE* data, DWORD room, WORD& written);                                     // 825a7e80
};

class UIpNetDriverXe : public UTcpNetDriver {
    DECLARE_CLASS(UIpNetDriverXe, UTcpNetDriver, UObject, 0xc, "XeDrv", "Engine")

    void TickFlush() override; // 825a81f8
    // gives a packet to all players but the one it came from
    void QueueVoice(FVoicePacket* packet, const UNetConnection* from); // 825a8140
};
