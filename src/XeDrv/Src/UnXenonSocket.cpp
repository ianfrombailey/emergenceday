// the network of the console: how it is started and how names are looked up.
#include "UnConfig.h"
#include "UnMisc.h"
#include "UnOutputDevices.h"
#include "UnSocket.h"
#include "UnSystem.h"
#include "XeDrvXdk.h"

#include <algorithm>
#include <sys/socket.h>

namespace {

UBOOL GIpInitialized; // 82becae8

// 82112448, its one object is at 82bbed08
class FSocketSubsystemXenon final : public FSocketSubsystem {
public:
    UBOOL Initialize(FString& error) override;
    void Shutdown() override;
    FSocket* CreateDGramSocket(UBOOL isPlain) override;
    INT GetLastErrorCode() override { return Xdk::WsaGetLastError(); } // 824a2bc8
    INT GetHostByName(const char* name, sockaddr_in& address) override;
    UBOOL RequiresChatDataBeSeparate() override { return UsesVDP; } // 8261db40
    UBOOL GetHostName(FString& name) override;
    UBOOL GetLocalHostAddr(FOutputDevice& ar, sockaddr_in& address) override;

private:
    UBOOL TriedToInitialize = 0; // 0x04
    UBOOL UsesVDP = 0;           // 0x0c
    UBOOL IsSecure = 0;          // 0x10
};

// a value over 255 does not fit and becomes 0, which is the default of the system
void ReadStartupValue(const TCHAR* key, u8& to)
{
    INT value = 0;
    if (GConfig->GetInt(TEXT("XeWinSock"), key, value, GEngineIni))
        to = static_cast<u8>(std::clamp(value, 0, 0x100));
}

}

// 824a2bd0
UBOOL FSocketSubsystemXenon::Initialize(FString& error)
{
    if (TriedToInitialize)
        return GIpInitialized;
    TriedToInitialize = 1;
    UsesVDP = 1;
    IsSecure = 1;

    constexpr u8 StartupFlags = 6; // the memory for all sockets is taken at the start
    Xdk::XNetStartupParams params{};
    params.SizeOfStruct = sizeof(params);
    params.Flags |= StartupFlags;
    if (GConfig) {
        ReadStartupValue(TEXT("MaxDgramSockets"), params.MaxDgramSockets);
        ReadStartupValue(TEXT("MaxStreamSockets"), params.MaxStreamSockets);
        ReadStartupValue(TEXT("DefaultRecvBufsizeInK"), params.DefaultRecvBufsizeInK);
        ReadStartupValue(TEXT("DefaultSendBufsizeInK"), params.DefaultSendBufsizeInK);
    }
    if (Xdk::XNetStartup(params) != 0) {
        error = Printf(TEXT("XNetStartup() failed with 0x%X"), Xdk::GetLastError());
        return GIpInitialized;
    }
    if (Xdk::WsaStartup(0x101) != 0)
        return GIpInitialized;
    if (const u32 result = Xdk::XOnlineStartup())
        error = Printf(TEXT("XOnlineStartup() failed with 0x%X"), result);
    else
        GIpInitialized = 1;
    return GIpInitialized;
}
// 824a2e50
void FSocketSubsystemXenon::Shutdown()
{
    Xdk::XOnlineCleanup();
    Xdk::WsaCleanup();
    Xdk::XNetCleanup();
    GIpInitialized = 0;
}
// 824a2e88: the console opens protocol 254 here, which carries voice beside the encrypted data. no other system knows it, so both
// kinds are plain udp and the voice travels behind the size word of the packet.
FSocket* FSocketSubsystemXenon::CreateDGramSocket(UBOOL)
{
    const INT handle = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    return handle != -1 ? new FSocket(handle) : nullptr;
}
// 824a2f20: waits for the answer
INT FSocketSubsystemXenon::GetHostByName(const char* name, sockaddr_in& address)
{
    constexpr INT HostNotFound = 11001;
    address.sin_port = 0;
    Xdk::XNetDns* dns = nullptr;
    INT error = Xdk::XNetDnsLookup(name, dns);
    if (error != 0 || !dns)
        return error;
    while (dns->Status == Xdk::XNetDns::InProgress)
        Xdk::Sleep(100);
    // a look up that failed itself is not reported, the address stays as it was
    if (dns->Status == 0) {
        if (static_cast<s32>(dns->Count) > 0)
            address.sin_addr.s_addr = dns->Addresses[0];
        else
            error = HostNotFound;
    }
    Xdk::XNetDnsRelease(dns);
    return error;
}
// 824a2fe8
UBOOL FSocketSubsystemXenon::GetHostName(FString& name)
{
    name = TEXT("Xenon");
    return 1;
}
// 824a3018: waits until the machine has an address
UBOOL FSocketSubsystemXenon::GetLocalHostAddr(FOutputDevice&, sockaddr_in& address)
{
    u32 own = 0;
    while (Xdk::XNetGetTitleAddress(own) == 0)
        Xdk::Sleep(100);
    address.sin_addr.s_addr = own;
    return 1;
}

// makes the subsystem of the console the one in use, a part of 82331b60
void InitXenonSockets()
{
    static FSocketSubsystemXenon subsystem;
    GSocketSubsystem = &subsystem;
    FString error;
    if (!GSocketSubsystem->Initialize(error))
        GLog->Logf(TEXT("%s"), *error);
}
