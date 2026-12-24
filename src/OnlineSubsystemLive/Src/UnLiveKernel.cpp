// calls of the console's system library. a port gives each of these its own body.
#include "UnLiveSystem.h"

DWORD XShowSigninUI(DWORD numPanes, DWORD flags) { NOT_PORTED(0x827a8808); }
DWORD XShowFriendsUI(DWORD user) { NOT_PORTED(0x827a8810); }
DWORD XShowPlayersUI(DWORD user) { NOT_PORTED(0x827a8818); }
DWORD XShowMessagesUI(DWORD user) { NOT_PORTED(0x827a8820); }
DWORD XShowGamerCardUI(DWORD user, FUniqueNetId player) { NOT_PORTED(0x827a8830); }
DWORD XShowAchievementsUI(DWORD user) { NOT_PORTED(0x827a8838); }
DWORD XShowPlayerReviewUI(DWORD user, FUniqueNetId player) { NOT_PORTED(0x827a8840); }
DWORD XShowMarketplaceUI(DWORD user, DWORD entryPoint, QWORD offer, DWORD categories) { NOT_PORTED(0x827a8848); }
DWORD XShowFriendRequestUI(DWORD user, FUniqueNetId player) { NOT_PORTED(0x827a8868); }
DWORD XContentGetDeviceState(DWORD device, void* overlapped) { NOT_PORTED(0x82611870); }
DWORD XUserGetName(DWORD user, char* name, DWORD size) { NOT_PORTED(0x82611bd8); }
DWORD XUserAreUsersFriends(DWORD user, const FUniqueNetId* players, DWORD count, UBOOL* result, void* overlapped) { NOT_PORTED(0x82611be8); }
DWORD XUserCheckPrivilege(DWORD user, DWORD privilege, UBOOL* result) { NOT_PORTED(0x82611bf0); }
DWORD XUserGetXUID(DWORD user, FUniqueNetId& player) { NOT_PORTED(0x82611e40); }
DWORD XUserGetSigninState(DWORD user) { NOT_PORTED(0x82611be0); }
DWORD XUserMuteListQuery(DWORD user, FUniqueNetId player, UBOOL* result) { NOT_PORTED(0x828ce6d0); }
DWORD XNetGetEthernetLinkStatus() { NOT_PORTED(0x826ba118); }
DWORD XOnlineGetNatType() { NOT_PORTED(0x828cd3c0); }
DWORD XShowKeyboardUI(DWORD user, DWORD flags, const TCHAR* text, const TCHAR* title, const TCHAR* description, TCHAR* result, DWORD resultLength, FLiveOverlapped* overlapped) { NOT_PORTED(0x827a8828); }
DWORD XShowDeviceSelectorUI(DWORD user, DWORD contentType, DWORD flags, QWORD size, INT* device, FLiveOverlapped* overlapped) { NOT_PORTED(0x827a8858); }
DWORD XShowGameInviteUI(DWORD user, const FUniqueNetId* players, DWORD count, const TCHAR* text) { NOT_PORTED(0x827a8860); }
DWORD XStringVerify(DWORD flags, const char* language, DWORD count, const FLiveVerifyText* texts, DWORD resultSize, FLiveVerifyResult* result, FLiveOverlapped* overlapped) { NOT_PORTED(0x828cda60); }
DWORD XGetLanguage() { NOT_PORTED(0x826125c8); }
void XNotifyPositionUI(DWORD position) { NOT_PORTED(0x82ac6a04); }
void* XNotifyCreateListener(QWORD areas) { NOT_PORTED(0x827a90a8); }
UBOOL XNotifyGetNext(void* listener, DWORD filter, DWORD* id, DWORD* parameter) { NOT_PORTED(0x82ac69f4); }
DWORD XInputGetCapabilities(DWORD user, DWORD flags, void* capabilities) { NOT_PORTED(0x826127c0); }
DWORD XGetOverlappedExtendedError(FLiveOverlapped* overlapped) { NOT_PORTED(0x827a9080); }
DWORD XEnumerate(void* enumerator, void* buffer, DWORD size, DWORD* count, FLiveOverlapped* overlapped) { NOT_PORTED(0x826120b0); }
UBOOL XCloseHandle(void* handle) { NOT_PORTED(0x82612078); }
void XSleep(DWORD milliseconds) { NOT_PORTED(0x826128b8); }
DWORD XUserSetContext(DWORD user, DWORD context, DWORD value, FLiveOverlapped* overlapped) { NOT_PORTED(0x82611a98); }
DWORD XUserSetPresence(DWORD user, DWORD context, DWORD value) { NOT_PORTED(0x82611b30); }
DWORD XUserSetProperty(DWORD user, DWORD property, DWORD size, const void* value, FLiveOverlapped* overlapped) { NOT_PORTED(0x82611b38); }
DWORD XUserAwardGamerPicture(DWORD user, DWORD picture, DWORD reserved, FLiveOverlapped* overlapped) { NOT_PORTED(0x82611e28); }
DWORD XUserWriteAchievements(DWORD count, const FLiveAchievement* achievements, FLiveOverlapped* overlapped) { NOT_PORTED(0x82611a18); }
DWORD XUserReadProfileSettings(DWORD title, DWORD user, DWORD count, const DWORD* ids, DWORD* size, FLiveProfileSettings* results, FLiveOverlapped* overlapped) { NOT_PORTED(0x828cd6f0); }
DWORD XUserWriteProfileSettings(DWORD user, DWORD count, const FLiveProfileSetting* settings, FLiveOverlapped* overlapped) { NOT_PORTED(0x828cd758); }
DWORD XUserReadStats(DWORD title, DWORD count, const FUniqueNetId* players, DWORD numSpecs, const FLiveStatsSpec* specs, DWORD* size, FLiveStatsResults* results, FLiveOverlapped* overlapped) { NOT_PORTED(0x82611c80); }
DWORD XUserCreateStatsEnumeratorByRank(DWORD title, DWORD firstRank, DWORD numRows, DWORD numSpecs, const FLiveStatsSpec* specs, DWORD* size, void** enumerator) { NOT_PORTED(0x82611d68); }
DWORD XUserCreateStatsEnumeratorByPlayer(DWORD title, FUniqueNetId player, DWORD numRows, DWORD numSpecs, const FLiveStatsSpec* specs, DWORD* size, void** enumerator) { NOT_PORTED(0x82611dc8); }
DWORD XFriendsCreateEnumerator(DWORD user, DWORD first, DWORD count, DWORD* size, void** enumerator) { NOT_PORTED(0x828cd7d0); }
DWORD XContentCreateEnumerator(DWORD user, DWORD device, DWORD type, DWORD flags, DWORD count, DWORD* size, void** enumerator) { NOT_PORTED(0x82611868); }
DWORD XContentCreate(DWORD user, const char* root, const FLiveContent* content, DWORD flags, DWORD* disposition, DWORD* license, FLiveOverlapped* overlapped) { NOT_PORTED(0x82611900); }
DWORD XContentGetMarketplaceCounts(DWORD user, DWORD categories, DWORD size, FLiveOfferCounts* counts, FLiveOverlapped* overlapped) { NOT_PORTED(0x828ce720); }
DWORD XContentGetDeviceData(DWORD deviceId, FContentDeviceData& data) { NOT_PORTED(0x82611878); }
DWORD XSessionCreate(DWORD flags, DWORD user, DWORD publicSlots, DWORD privateSlots, QWORD* nonce, FLiveHostInfo* info, FLiveOverlapped* overlapped, void** session) { NOT_PORTED(0x828cdca0); }
DWORD XSessionModify(void* session, DWORD flags, DWORD publicSlots, DWORD privateSlots, FLiveOverlapped* overlapped) { NOT_PORTED(0x828cde30); }
DWORD XSessionDelete(void* session, FLiveOverlapped* overlapped) { NOT_PORTED(0x828cded0); }
DWORD XSessionJoinLocal(void* session, DWORD count, const DWORD* users, const UBOOL* bPrivate, FLiveOverlapped* overlapped) { NOT_PORTED(0x828cdf80); }
DWORD XSessionJoinRemote(void* session, DWORD count, const FUniqueNetId* players, const UBOOL* bPrivate, FLiveOverlapped* overlapped) { NOT_PORTED(0x828ce028); }
DWORD XSessionLeaveRemote(void* session, DWORD count, const FUniqueNetId* players, FLiveOverlapped* overlapped) { NOT_PORTED(0x828ce0d0); }
DWORD XSessionArbitrationRegister(void* session, DWORD flags, QWORD nonce, DWORD* size, FLiveRegistrants* results, FLiveOverlapped* overlapped) { NOT_PORTED(0x828ce178); }
DWORD XSessionStart(void* session, DWORD flags, FLiveOverlapped* overlapped) { NOT_PORTED(0x828ce250); }
DWORD XSessionEnd(void* session, FLiveOverlapped* overlapped) { NOT_PORTED(0x828ce2e8); }
DWORD XSessionSearch(DWORD query, DWORD user, DWORD numResults, WORD numProperties, WORD numContexts, const FLiveProperty* properties, const FLiveContext* contexts, DWORD* size, FLiveSearchResults* results, FLiveOverlapped* overlapped) { NOT_PORTED(0x828ce398); }
DWORD XSessionSearchByID(FLiveSessionId session, DWORD user, DWORD* size, FLiveSearchResults* results, FLiveOverlapped* overlapped) { NOT_PORTED(0x828ce488); }
DWORD XSessionFlushStats(void* session, FLiveOverlapped* overlapped) { NOT_PORTED(0x828ce570); }
DWORD XSessionWriteStats(void* session, FUniqueNetId player, DWORD count, const FLiveStatsWrite* views, FLiveOverlapped* overlapped) { NOT_PORTED(0x828ce610); }
DWORD XInviteGetAcceptedInfo(DWORD user, FLiveInvite* invite) { NOT_PORTED(0x828cd930); }
DWORD XNetRandom(BYTE* data, DWORD size) { NOT_PORTED(0x826b9fe0); }
DWORD XNetCreateKey(FLiveSessionId* session, FLiveSessionKey* key) { NOT_PORTED(0x826b9ff0); }
DWORD XNetRegisterKey(const FLiveSessionId* session, const FLiveSessionKey* key) { NOT_PORTED(0x826ba000); }
DWORD XNetUnregisterKey(const FLiveSessionId* session) { NOT_PORTED(0x826ba010); }
DWORD XNetXnAddrToInAddr(const FLiveAddress* address, const FLiveSessionId* session, BYTE* ip) { NOT_PORTED(0x826ba020); }
DWORD XNetQosListen(const FLiveSessionId* session, const BYTE* data, DWORD size, DWORD bitsPerSecond, DWORD flags) { NOT_PORTED(0x826ba060); }
DWORD XNetQosLookup(DWORD count, const FLiveAddress** addresses, const FLiveSessionId** sessions, const FLiveSessionKey** keys, DWORD numProbes, DWORD bitsPerSecond, DWORD flags, void* event, FLiveHostReplies** replies) { NOT_PORTED(0x826ba080); }
DWORD XNetQosRelease(FLiveHostReplies* replies) { NOT_PORTED(0x826ba0e8); }
DWORD XNetGetTitleXnAddr(FLiveAddress* address) { NOT_PORTED(0x826ba0f8); }
INT CreateVoiceEngine(const FLiveVoiceSettings* settings, void** workerThread, FLiveVoiceEngine** engine) { NOT_PORTED(0x8293e8a0); }
INT XSetThreadProcessor(void* thread, DWORD processor) { NOT_PORTED(0x82613900); }

// a package holds blocks of 4 KB, with tables of hashes for each 170 blocks in up to three levels
QWORD XContentCalculateSize(QWORD contentSize, DWORD numberOfDirectories)
{
    constexpr QWORD BlockSize = 0x1000;
    constexpr QWORD BlocksPerTable = 170;
    const auto tablesFor = [](QWORD blocks) { return (blocks + BlocksPerTable - 1) / BlocksPerTable; };
    const QWORD directorySize = (static_cast<QWORD>(numberOfDirectories) * 0x40 + 0x103f) & ~(BlockSize - 1);
    const QWORD blocks = (directorySize * 2 + ((contentSize + BlockSize - 1) & ~(BlockSize - 1))) / BlockSize;
    const QWORD level0 = tablesFor(blocks);
    const QWORD level1 = level0 < 2 ? 0 : tablesFor(level0);
    const QWORD level2 = level1 < 2 ? 0 : tablesFor(level1);
    return ((level0 + level1 + level2) * 2 + blocks + 26) * BlockSize;
}
