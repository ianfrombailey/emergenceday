// the script natives of the online subsystem: they read their parameters and call the method.
#include "OnlineSubsystemLiveClasses.h"
#include "UnClass.h"
#include "UnScript.h"

// 82487780
void UOnlineSubsystemLive::execInit(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = Init();
}

// 82487810
void UOnlineSubsystemLive::execShowLoginUI(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL_OPTX(bShowOnlineOnly, 0);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = ShowLoginUI(bShowOnlineOnly);
}

// 824878e8
void UOnlineSubsystemLive::execGetLoginStatus(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_FINISH;
    *static_cast<BYTE*>(Result) = GetLoginStatus(LocalUserNum);
}

// 82487998
void UOnlineSubsystemLive::execGetUniquePlayerId(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_GET_STRUCT_REF(FUniqueNetId, PlayerID);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = GetUniquePlayerId(LocalUserNum, *PlayerID);
}

// 82487ac0
void UOnlineSubsystemLive::execGetPlayerNickname(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_FINISH;
    *static_cast<FString*>(Result) = GetPlayerNickname(LocalUserNum);
}

// 82487ba8
void UOnlineSubsystemLive::execCanPlayOnline(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_FINISH;
    *static_cast<BYTE*>(Result) = CanPlayOnline(LocalUserNum);
}

// 82487c58
void UOnlineSubsystemLive::execCanCommunicate(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_FINISH;
    *static_cast<BYTE*>(Result) = CanCommunicate(LocalUserNum);
}

// 82487d08
void UOnlineSubsystemLive::execCanDownloadUserContent(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_FINISH;
    *static_cast<BYTE*>(Result) = CanDownloadUserContent(LocalUserNum);
}

// 82487db8
void UOnlineSubsystemLive::execCanPurchaseContent(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_FINISH;
    *static_cast<BYTE*>(Result) = CanPurchaseContent(LocalUserNum);
}

// 82487e68
void UOnlineSubsystemLive::execCanViewPlayerProfiles(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_FINISH;
    *static_cast<BYTE*>(Result) = CanViewPlayerProfiles(LocalUserNum);
}

// 82487f18
void UOnlineSubsystemLive::execCanShowPresenceInformation(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_FINISH;
    *static_cast<BYTE*>(Result) = CanShowPresenceInformation(LocalUserNum);
}

// 82487fc8
void UOnlineSubsystemLive::execIsFriend(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_GET_STRUCT(FUniqueNetId, PlayerID);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = IsFriend(LocalUserNum, PlayerID);
}

// 824880a8
void UOnlineSubsystemLive::execAreAnyFriends(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_GET_STRUCT_REF(TArray<FFriendsQuery>, Query);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = AreAnyFriends(LocalUserNum, *Query);
}

// 82488208
void UOnlineSubsystemLive::execIsMuted(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_GET_STRUCT(FUniqueNetId, PlayerID);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = IsMuted(LocalUserNum, PlayerID);
}

// 824882e8
void UOnlineSubsystemLive::execShowFriendsUI(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = ShowFriendsUI(LocalUserNum);
}

// 82488398
void UOnlineSubsystemLive::execShowFriendsInviteUI(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_GET_STRUCT(FUniqueNetId, PlayerID);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = ShowFriendsInviteUI(LocalUserNum, PlayerID);
}

// 82488478
void UOnlineSubsystemLive::execShowFeedbackUI(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_GET_STRUCT(FUniqueNetId, PlayerID);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = ShowFeedbackUI(LocalUserNum, PlayerID);
}

// 82488558
void UOnlineSubsystemLive::execShowGamerCardUI(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_GET_STRUCT(FUniqueNetId, PlayerID);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = ShowGamerCardUI(LocalUserNum, PlayerID);
}

// 82488638
void UOnlineSubsystemLive::execShowMessagesUI(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = ShowMessagesUI(LocalUserNum);
}

// 824886e8
void UOnlineSubsystemLive::execShowAchievementsUI(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = ShowAchievementsUI(LocalUserNum);
}

// 82488798
void UOnlineSubsystemLive::execShowPlayersUI(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = ShowPlayersUI(LocalUserNum);
}

// 82488848
void UOnlineSubsystemLive::execShowKeyboardUI(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_GET_STR(TitleText);
    P_GET_STR(DescriptionText);
    P_GET_UBOOL_OPTX(bShouldValidate, 1);
    GRuntimeUCFlags &= ~RUC_SkippedOptionalParm;
    P_GET_STR(DefaultText);
    P_GET_INT_OPTX(MaxResultLength, 256);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = ShowKeyboardUI(LocalUserNum, TitleText, DescriptionText, bShouldValidate, DefaultText, MaxResultLength);
}

// 82488ae0
void UOnlineSubsystemLive::execHasLinkConnection(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = HasLinkConnection();
}

// 82488b70
void UOnlineSubsystemLive::execSetNetworkNotificationPosition(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(NewPos);
    P_FINISH;
    SetNetworkNotificationPosition(NewPos);
}

// 82488c18
void UOnlineSubsystemLive::execIsControllerConnected(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(ControllerId);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = IsControllerConnected(ControllerId);
}

// 82488cc8
void UOnlineSubsystemLive::execGetNATType(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<BYTE*>(Result) = GetNATType();
}

// 82488d58
void UOnlineSubsystemLive::execCreateOnlineGame(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(HostingPlayerNum);
    P_GET_OBJECT(UOnlineGameSettings, NewGameSettings);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = CreateOnlineGame(HostingPlayerNum, NewGameSettings);
}

// 82488e40
void UOnlineSubsystemLive::execDestroyOnlineGame(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = DestroyOnlineGame();
}

// 82488ed0
void UOnlineSubsystemLive::execFindOnlineGames(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(SearchingPlayerNum);
    P_GET_OBJECT(UOnlineGameSearch, SearchSettings);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = FindOnlineGames(SearchingPlayerNum, SearchSettings);
}

// 82488fb8
void UOnlineSubsystemLive::execFreeSearchResults(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    FreeSearchResults();
}

// 82489038
void UOnlineSubsystemLive::execJoinOnlineGame(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(PlayerNum);
    P_GET_STRUCT_REF(FOnlineGameSearchResult, DesiredGame);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = JoinOnlineGame(PlayerNum, *DesiredGame);
}

// 82489160
void UOnlineSubsystemLive::execGetResolvedConnectString(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR_REF(ConnectInfo);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = GetResolvedConnectString(*ConnectInfo);
}

// 82489290
void UOnlineSubsystemLive::execRegisterPlayer(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FUniqueNetId, PlayerID);
    P_GET_UBOOL(bWasInvited);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = RegisterPlayer(PlayerID, bWasInvited);
}

// 82489388
void UOnlineSubsystemLive::execUnregisterPlayer(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FUniqueNetId, PlayerID);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = UnregisterPlayer(PlayerID);
}

// 82489430
void UOnlineSubsystemLive::execReadProfileSettings(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_GET_OBJECT(UOnlineProfileSettings, ProfileSettings);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = ReadProfileSettings(LocalUserNum, ProfileSettings);
}

// 82489518
void UOnlineSubsystemLive::execWriteProfileSettings(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_GET_OBJECT(UOnlineProfileSettings, ProfileSettings);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = WriteProfileSettings(LocalUserNum, ProfileSettings);
}

// 82489600
void UOnlineSubsystemLive::execSetRichPresence(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_GET_INT(PresenceMode);
    P_GET_STRUCT_REF(TArray<FLocalizedStringSetting>, LocalizedStringSettings);
    P_GET_STRUCT_REF(TArray<FSettingsProperty>, Properties);
    P_FINISH;
    SetRichPresence(LocalUserNum, PresenceMode, *LocalizedStringSettings, *Properties);
}

// 824897e8
void UOnlineSubsystemLive::execShowInviteUI(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    GRuntimeUCFlags &= ~RUC_SkippedOptionalParm;
    P_GET_STR(InviteText);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = ShowInviteUI(LocalUserNum, InviteText);
}

// 82489918
void UOnlineSubsystemLive::execShowContentMarketplaceUI(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = ShowContentMarketplaceUI(LocalUserNum);
}

// 824899c8
void UOnlineSubsystemLive::execShowMembershipMarketplaceUI(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = ShowMembershipMarketplaceUI(LocalUserNum);
}

// 82489a78
void UOnlineSubsystemLive::execShowDeviceSelectionUI(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_GET_INT(SizeNeeded);
    P_GET_UBOOL_OPTX(bForceShowUI, 0);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = ShowDeviceSelectionUI(LocalUserNum, SizeNeeded, bForceShowUI);
}

// 82489bb8
void UOnlineSubsystemLive::execGetDeviceSelectionResults(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalPlayerNum);
    P_GET_STR_REF(DeviceName);
    P_FINISH;
    *static_cast<INT*>(Result) = GetDeviceSelectionResults(LocalPlayerNum, *DeviceName);
}

// 82489d18
void UOnlineSubsystemLive::execIsDeviceValid(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(DeviceID);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = IsDeviceValid(DeviceID);
}

// 82489dc8
void UOnlineSubsystemLive::execUnlockAchievement(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_GET_INT(AchievementId);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = UnlockAchievement(LocalUserNum, AchievementId);
}

// 82489eb0
void UOnlineSubsystemLive::execUnlockGamerPicture(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_GET_INT(PictureId);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = UnlockGamerPicture(LocalUserNum, PictureId);
}

// 82489f98
void UOnlineSubsystemLive::execStartOnlineGame(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = StartOnlineGame();
}

// 8248a028
void UOnlineSubsystemLive::execEndOnlineGame(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = EndOnlineGame();
}

// 8248a0b8
void UOnlineSubsystemLive::execRegisterForArbitration(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = RegisterForArbitration();
}

// 8248a148
void UOnlineSubsystemLive::execWriteArbitrationData(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = WriteArbitrationData();
}

// 8248a1d8
void UOnlineSubsystemLive::execAcceptGameInvite(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = AcceptGameInvite(LocalUserNum);
}

// 8248a288
void UOnlineSubsystemLive::execReadFriendsList(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_GET_INT_OPTX(Count, 0);
    P_GET_INT_OPTX(StartingAt, 0);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = ReadFriendsList(LocalUserNum, Count, StartingAt);
}

// 8248a3c0
void UOnlineSubsystemLive::execGetFriendsList(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_GET_STRUCT_REF(TArray<FOnlineFriend>, Friends);
    P_GET_INT_OPTX(Count, 0);
    P_GET_INT_OPTX(StartingAt, 0);
    P_FINISH;
    *static_cast<BYTE*>(Result) = GetFriendsList(LocalUserNum, *Friends, Count, StartingAt);
}

// 8248a588
void UOnlineSubsystemLive::execReadContentList(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = ReadContentList(LocalUserNum);
}

// 8248a638
void UOnlineSubsystemLive::execGetContentList(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_GET_STRUCT_REF(TArray<FOnlineContent>, ContentList);
    P_FINISH;
    *static_cast<BYTE*>(Result) = GetContentList(LocalUserNum, *ContentList);
}

// 8248a778
void UOnlineSubsystemLive::execQueryAvailableDownloads(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = QueryAvailableDownloads(LocalUserNum);
}

// 8248a828
void UOnlineSubsystemLive::execRegisterLocalTalker(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = RegisterLocalTalker(LocalUserNum);
}

// 8248a8d8
void UOnlineSubsystemLive::execUnregisterLocalTalker(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = UnregisterLocalTalker(LocalUserNum);
}

// 8248a988
void UOnlineSubsystemLive::execRegisterRemoteTalker(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FUniqueNetId, PlayerID);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = RegisterRemoteTalker(PlayerID);
}

// 8248aa30
void UOnlineSubsystemLive::execUnregisterRemoteTalker(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FUniqueNetId, PlayerID);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = UnregisterRemoteTalker(PlayerID);
}

// 8248aad8
void UOnlineSubsystemLive::execIsLocalPlayerTalking(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = IsLocalPlayerTalking(LocalUserNum);
}

// 8248ab88
void UOnlineSubsystemLive::execIsRemotePlayerTalking(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FUniqueNetId, PlayerID);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = IsRemotePlayerTalking(PlayerID);
}

// 8248ac30
void UOnlineSubsystemLive::execIsHeadsetPresent(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = IsHeadsetPresent(LocalUserNum);
}

// 8248ace0
void UOnlineSubsystemLive::execSetRemoteTalkerPriority(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_GET_STRUCT(FUniqueNetId, PlayerID);
    P_GET_INT(Priority);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = SetRemoteTalkerPriority(LocalUserNum, PlayerID, Priority);
}

// 8248adf8
void UOnlineSubsystemLive::execMuteRemoteTalker(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_GET_STRUCT(FUniqueNetId, PlayerID);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = MuteRemoteTalker(LocalUserNum, PlayerID);
}

// 8248aed8
void UOnlineSubsystemLive::execUnmuteRemoteTalker(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_GET_STRUCT(FUniqueNetId, PlayerID);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = UnmuteRemoteTalker(LocalUserNum, PlayerID);
}

// 8248afb8
void UOnlineSubsystemLive::execReadOnlineStats(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT_REF(TArray<FUniqueNetId>, Players);
    P_GET_OBJECT(UOnlineStatsRead, StatsRead);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = ReadOnlineStats(*Players, StatsRead);
}

// 8248b0f8
void UOnlineSubsystemLive::execReadOnlineStatsForFriends(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_GET_OBJECT(UOnlineStatsRead, StatsRead);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = ReadOnlineStatsForFriends(LocalUserNum, StatsRead);
}

// 8248b1e0
void UOnlineSubsystemLive::execReadOnlineStatsByRank(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UOnlineStatsRead, StatsRead);
    P_GET_INT_OPTX(StartIndex, 1);
    P_GET_INT_OPTX(NumToRead, 100);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = ReadOnlineStatsByRank(StatsRead, StartIndex, NumToRead);
}

// 8248b320
void UOnlineSubsystemLive::execReadOnlineStatsByRankAroundPlayer(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(LocalUserNum);
    P_GET_OBJECT(UOnlineStatsRead, StatsRead);
    P_GET_INT_OPTX(NumRows, 10);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = ReadOnlineStatsByRankAroundPlayer(LocalUserNum, StatsRead, NumRows);
}

// 8248b450
void UOnlineSubsystemLive::execFreeStats(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UOnlineStatsRead, StatsRead);
    P_FINISH;
    FreeStats(StatsRead);
}

// 8248b4f8
void UOnlineSubsystemLive::execWriteOnlineStats(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FUniqueNetId, Player);
    P_GET_OBJECT(UOnlineStatsWrite, StatsWrite);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = WriteOnlineStats(Player, StatsWrite);
}

// 8248b5d8
void UOnlineSubsystemLive::execFlushOnlineStats(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = FlushOnlineStats();
}

// 8248b668
void UOnlineSubsystemLive::execWriteTrueSkillForDroppedPlayer(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FUniqueNetId, NetId);
    P_FINISH;
    WriteTrueSkillForDroppedPlayer(NetId);
}
