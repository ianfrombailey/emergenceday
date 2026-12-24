// what the online subsystem tells about the players on this console, and the system screens it opens for them.
#include "UnLiveSystem.h"

// 824aa1a0
UBOOL UOnlineSubsystemLive::ShowLoginUI(UBOOL bShowOnlineOnly)
{
    if (NumLogins != 1 && NumLogins != 2 && NumLogins != 4)
        NumLogins = 1;
    if (XShowSigninUI(NumLogins, bShowOnlineOnly ? SIGNIN_OnlineOnly : 0) != 0)
        return 0;
    bIsInSignInUI = 1;
    return 1;
}

// 824aa220
BYTE UOnlineSubsystemLive::GetLoginStatus(BYTE localUserNum)
{
    if (localUserNum >= MAX_LocalUsers)
        return LS_NotLoggedIn;
    const DWORD state = XUserGetSigninState(localUserNum);
    return state == 2 ? LS_LoggedIn : state == 1 ? LS_UsingLocalProfile : LS_NotLoggedIn;
}

// 824aa2a8
UBOOL UOnlineSubsystemLive::GetUniquePlayerId(BYTE localUserNum, FUniqueNetId& playerId)
{
    return localUserNum < MAX_LocalUsers && XUserGetXUID(localUserNum, playerId) == 0;
}

// 824aa300
FString UOnlineSubsystemLive::GetPlayerNickname(BYTE localUserNum)
{
    char name[32];
    if (localUserNum >= MAX_LocalUsers || XUserGetName(localUserNum, name, sizeof(name)) != 0)
        name[0] = 0;
    TCHAR text[32];
    INT i = 0;
    for (; name[i] && i < 31; i++)
        text[i] = static_cast<BYTE>(name[i]);
    text[i] = 0;
    return FString(text);
}

// a right that is given or not. it is given when the system cannot tell
static BYTE GetPrivilege(DWORD user, EUserPrivilege privilege)
{
    UBOOL bHas = 0;
    if (user >= MAX_LocalUsers)
        return FPL_Disabled;
    return XUserCheckPrivilege(user, privilege, &bHas) != 0 || bHas == 1 ? FPL_Enabled : FPL_Disabled;
}

// a right that can also be given for friends only
static BYTE GetPrivilege(DWORD user, EUserPrivilege everybody, EUserPrivilege friends)
{
    UBOOL bHas = 0;
    if (user >= MAX_LocalUsers)
        return FPL_Disabled;
    if (XUserCheckPrivilege(user, everybody, &bHas) != 0 || bHas == 1 || XUserCheckPrivilege(user, friends, &bHas) != 0)
        return FPL_Enabled;
    return bHas == 1 ? FPL_EnabledFriendsOnly : FPL_Disabled;
}

// 824aa390
BYTE UOnlineSubsystemLive::CanPlayOnline(BYTE localUserNum) { return GetPrivilege(localUserNum, PRIVILEGE_Multiplayer); }

// 824aa420
BYTE UOnlineSubsystemLive::CanCommunicate(BYTE localUserNum)
{
    return GetPrivilege(localUserNum, PRIVILEGE_Communications, PRIVILEGE_CommunicationsFriends);
}

// 824aa4d0
BYTE UOnlineSubsystemLive::CanDownloadUserContent(BYTE localUserNum)
{
    return GetPrivilege(localUserNum, PRIVILEGE_UserContent, PRIVILEGE_UserContentFriends);
}

// 824aa580
BYTE UOnlineSubsystemLive::CanViewPlayerProfiles(BYTE localUserNum)
{
    return GetPrivilege(localUserNum, PRIVILEGE_Profiles, PRIVILEGE_ProfilesFriends);
}

// 824aa630
BYTE UOnlineSubsystemLive::CanShowPresenceInformation(BYTE localUserNum)
{
    return GetPrivilege(localUserNum, PRIVILEGE_Presence, PRIVILEGE_PresenceFriends);
}

// 824aa6e0
BYTE UOnlineSubsystemLive::CanPurchaseContent(BYTE localUserNum) { return GetPrivilege(localUserNum, PRIVILEGE_PurchaseContent); }

// 824aa770
UBOOL UOnlineSubsystemLive::IsFriend(BYTE localUserNum, FUniqueNetId playerId)
{
    UBOOL bIsFriend = 0;
    if (localUserNum >= MAX_LocalUsers || XUserAreUsersFriends(localUserNum, &playerId, 1, &bIsFriend, nullptr) != 0)
        return 0;
    return bIsFriend;
}

// 824aa7d0: kept from the console: the first question that works ends the loop, and its answer is thrown away
UBOOL UOnlineSubsystemLive::AreAnyFriends(BYTE localUserNum, TArray<FFriendsQuery>& query)
{
    if (localUserNum >= MAX_LocalUsers)
        return 0;
    for (INT i = 0; i < query.Num(); i++) {
        UBOOL bIsFriend = 0;
        if (XUserAreUsersFriends(localUserNum, &query(i).UniqueId, 1, &bIsFriend, nullptr) == 0) {
            query(i).bIsFriend = 0;
            return 1;
        }
        query(i).bIsFriend = bIsFriend & 1;
    }
    return 0;
}

// 824aa8a8
UBOOL UOnlineSubsystemLive::IsMuted(BYTE localUserNum, FUniqueNetId playerId)
{
    UBOOL bIsMuted = 0;
    if (localUserNum < MAX_LocalUsers)
        XUserMuteListQuery(localUserNum, playerId, &bIsMuted);
    return bIsMuted;
}

// 824aa8f0
UBOOL UOnlineSubsystemLive::ShowFriendsUI(BYTE localUserNum) { return localUserNum < MAX_LocalUsers && XShowFriendsUI(localUserNum) == 0; }
// 824aa948
UBOOL UOnlineSubsystemLive::ShowFriendsInviteUI(BYTE localUserNum, FUniqueNetId playerId)
{
    return localUserNum < MAX_LocalUsers && XShowFriendRequestUI(localUserNum, playerId) == 0;
}
// 824aa9a0
UBOOL UOnlineSubsystemLive::ShowFeedbackUI(BYTE localUserNum, FUniqueNetId playerId)
{
    return localUserNum < MAX_LocalUsers && XShowPlayerReviewUI(localUserNum, playerId) == 0;
}
// 824aa9f8
UBOOL UOnlineSubsystemLive::ShowGamerCardUI(BYTE localUserNum, FUniqueNetId playerId)
{
    return localUserNum < MAX_LocalUsers && XShowGamerCardUI(localUserNum, playerId) == 0;
}
// 824aaa50
UBOOL UOnlineSubsystemLive::ShowMessagesUI(BYTE localUserNum) { return localUserNum < MAX_LocalUsers && XShowMessagesUI(localUserNum) == 0; }
// 824aaaa8
UBOOL UOnlineSubsystemLive::ShowAchievementsUI(BYTE localUserNum) { return localUserNum < MAX_LocalUsers && XShowAchievementsUI(localUserNum) == 0; }
// 824aab00
UBOOL UOnlineSubsystemLive::ShowPlayersUI(BYTE localUserNum) { return localUserNum < MAX_LocalUsers && XShowPlayersUI(localUserNum) == 0; }
// 824ada10
UBOOL UOnlineSubsystemLive::ShowContentMarketplaceUI(BYTE localUserNum)
{
    return localUserNum < MAX_LocalUsers && XShowMarketplaceUI(localUserNum, MARKETPLACE_Content, 0, 0xffffffff) == 0;
}
// 824ada70
UBOOL UOnlineSubsystemLive::ShowMembershipMarketplaceUI(BYTE localUserNum)
{
    return localUserNum < MAX_LocalUsers && XShowMarketplaceUI(localUserNum, MARKETPLACE_Membership, 0, 0xffffffff) == 0;
}

// 824aad60
UBOOL UOnlineSubsystemLive::HasLinkConnection() { return XNetGetEthernetLinkStatus() & 1; }

// 824aae20
UBOOL UOnlineSubsystemLive::IsControllerConnected(INT controllerId)
{
    const DWORD shift = controllerId & 0x3f;
    return shift < 32 && (LastInputDeviceConnectedMask & 1u << shift) != 0;
}

// 824aae40
BYTE UOnlineSubsystemLive::GetNATType()
{
    switch (XOnlineGetNatType()) {
    case 1: return NAT_Open;
    case 2: return NAT_Moderate;
    case 3: return NAT_Strict;
    default: return NAT_Unknown;
    }
}

// 824add00
UBOOL UOnlineSubsystemLive::IsDeviceValid(INT deviceId) { return deviceId > 0 && XContentGetDeviceState(deviceId, nullptr) == 0; }
