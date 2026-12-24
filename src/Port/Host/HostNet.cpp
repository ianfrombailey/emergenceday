// the network: it starts, but there is no online service behind it, so games are never found and none can be hosted online.
#include <cerrno>
#include <cstdlib>
#include <cstring>

#include "UnLiveSystem.h"
#include "WarContent.h"
#include "XeDrvXdk.h"

namespace {
constexpr DWORD NotLoggedOn = 0x80151802;
constexpr BYTE LocalAddress[4] = {127, 0, 0, 1};

DWORD Refuse(FLiveOverlapped* overlapped)
{
    if (overlapped)
        overlapped->Error = overlapped->ExtendedError = NotLoggedOn;
    return NotLoggedOn;
}
}

namespace Xdk {

s32 XNetStartup(const XNetStartupParams&) { return 0; }
s32 XNetCleanup() { return 0; }
s32 WsaStartup(u16) { return 0; }
s32 WsaCleanup() { return 0; }
// the game compares with the numbers of winsock
s32 WsaGetLastError()
{
    constexpr s32 winsockBase = 10000;
    switch (errno) {
    case EWOULDBLOCK: return winsockBase + 35;
    case EADDRINUSE: return winsockBase + 48;
    case ENETUNREACH: return winsockBase + 51;
    case ECONNABORTED: return winsockBase + 53;
    case ECONNRESET: case ECONNREFUSED: return winsockBase + 54;
    case ETIMEDOUT: return winsockBase + 60;
    case EHOSTUNREACH: return winsockBase + 65;
    default: return errno;
    }
}
s32 XNetDnsLookup(const char*, XNetDns*& dns)
{
    constexpr s32 hostNotFound = 11001;
    dns = new XNetDns{hostNotFound, 0, {}};
    return 0;
}
void XNetDnsRelease(XNetDns* dns) { delete dns; }
u32 XNetGetTitleAddress(u32& address)
{
    std::memcpy(&address, LocalAddress, sizeof(address));
    return 1;
}
u32 XOnlineStartup() { return 0; }
u32 XOnlineCleanup() { return 0; }

}

DWORD XNetGetEthernetLinkStatus() { return 0; }
DWORD XOnlineGetNatType() { return 1; }
DWORD XNetGetTitleXnAddr(FTitleNetAddress& address)
{
    std::memset(&address, 0, sizeof(address));
    std::memcpy(&address.Local, LocalAddress, sizeof(LocalAddress));
    return 1;
}
DWORD XNetGetTitleXnAddr(FLiveAddress* address) { return XNetGetTitleXnAddr(*reinterpret_cast<FTitleNetAddress*>(address)); }
DWORD XNetRandom(BYTE* data, DWORD size)
{
    arc4random_buf(data, size);
    return LIVE_Ok;
}
DWORD XNetCreateKey(FLiveSessionId* session, FLiveSessionKey* key)
{
    arc4random_buf(session, sizeof(*session));
    arc4random_buf(key, sizeof(*key));
    return LIVE_Ok;
}
DWORD XNetRegisterKey(const FLiveSessionId*, const FLiveSessionKey*) { return LIVE_Ok; }
DWORD XNetUnregisterKey(const FLiveSessionId*) { return LIVE_Ok; }
DWORD XNetXnAddrToInAddr(const FLiveAddress* address, const FLiveSessionId*, BYTE* ip)
{
    std::memcpy(ip, address->Data, 4);
    return LIVE_Ok;
}
DWORD XNetQosListen(const FLiveSessionId*, const BYTE*, DWORD, DWORD, DWORD) { return LIVE_Ok; }
DWORD XNetQosLookup(DWORD, const FLiveAddress**, const FLiveSessionId**, const FLiveSessionKey**, DWORD, DWORD, DWORD, void*, FLiveHostReplies**) { return NotLoggedOn; }
DWORD XNetQosRelease(FLiveHostReplies*) { return LIVE_Ok; }

DWORD XSessionCreate(DWORD, DWORD, DWORD, DWORD, QWORD*, FLiveHostInfo*, FLiveOverlapped* overlapped, void**) { return Refuse(overlapped); }
DWORD XSessionModify(void*, DWORD, DWORD, DWORD, FLiveOverlapped* overlapped) { return Refuse(overlapped); }
DWORD XSessionDelete(void*, FLiveOverlapped* overlapped) { return Refuse(overlapped); }
DWORD XSessionJoinLocal(void*, DWORD, const DWORD*, const UBOOL*, FLiveOverlapped* overlapped) { return Refuse(overlapped); }
DWORD XSessionJoinRemote(void*, DWORD, const FUniqueNetId*, const UBOOL*, FLiveOverlapped* overlapped) { return Refuse(overlapped); }
DWORD XSessionLeaveRemote(void*, DWORD, const FUniqueNetId*, FLiveOverlapped* overlapped) { return Refuse(overlapped); }
DWORD XSessionArbitrationRegister(void*, DWORD, QWORD, DWORD*, FLiveRegistrants*, FLiveOverlapped* overlapped) { return Refuse(overlapped); }
DWORD XSessionStart(void*, DWORD, FLiveOverlapped* overlapped) { return Refuse(overlapped); }
DWORD XSessionEnd(void*, FLiveOverlapped* overlapped) { return Refuse(overlapped); }
// a search works and finds nothing
static DWORD FindNothing(DWORD* size, FLiveSearchResults* results, FLiveOverlapped* overlapped)
{
    if (!results || *size < sizeof(FLiveSearchResults)) {
        *size = sizeof(FLiveSearchResults);
        return LIVE_InsufficientBuffer;
    }
    *results = {0, nullptr};
    if (!overlapped)
        return LIVE_Ok;
    overlapped->Error = overlapped->ExtendedError = LIVE_Ok;
    return LIVE_Pending;
}
DWORD XSessionSearch(DWORD, DWORD, DWORD, WORD, WORD, const FLiveProperty*, const FLiveContext*, DWORD* size, FLiveSearchResults* results, FLiveOverlapped* overlapped) { return FindNothing(size, results, overlapped); }
DWORD XSessionSearchByID(FLiveSessionId, DWORD, DWORD* size, FLiveSearchResults* results, FLiveOverlapped* overlapped) { return FindNothing(size, results, overlapped); }
DWORD XSessionFlushStats(void*, FLiveOverlapped* overlapped) { return Refuse(overlapped); }
DWORD XSessionWriteStats(void*, FUniqueNetId, DWORD, const FLiveStatsWrite*, FLiveOverlapped* overlapped) { return Refuse(overlapped); }
DWORD XInviteGetAcceptedInfo(DWORD, FLiveInvite*) { return NotLoggedOn; }
