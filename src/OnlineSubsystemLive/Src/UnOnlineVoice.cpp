// the talkers of an online game: who is known to the voice engine and how loud others are for a player.
#include "UnLiveTasks.h"
#include "EngineNames.h"

constexpr INT PRIORITY_Muted = -1;
static constexpr XeVoice::Mode ChatModes[] = {XeVoice::ChatMode};

// 824b17f0
static FRemoteTalker* FindRemoteTalker(UOnlineSubsystemLive* live, const FUniqueNetId& playerId)
{
    for (INT i = 0; i < live->RemoteTalkers.Num(); i++)
        if (memcmp(&live->RemoteTalkers(i).TalkerId, &playerId, sizeof(playerId)) == 0)
            return &live->RemoteTalkers(i);
    return nullptr;
}

static UBOOL ChangePriority(UOnlineSubsystemLive* live, FRemoteTalker* talker, BYTE localUserNum, INT priority)
{
    FTalkerPriority& own = talker->LocalPriorities[localUserNum];
    own.LastPriority = own.CurrentPriority;
    own.CurrentPriority = priority;
    return GetVoice(live)->SetPlaybackPriority(ToVoicePlayer(talker->TalkerId), localUserNum, priority) == 0;
}

// 824af398
UBOOL UOnlineSubsystemLive::RegisterLocalTalker(BYTE localUserNum)
{
    if (!GameSettings || !VoiceEngine)
        return 0;
    FLocalTalker& talker = LocalTalkers[localUserNum];
    if (XUserGetSigninState(localUserNum) == 0) {
        talker.bHasVoice = 0;
        talker.bUseLoopback = 0;
        return 0;
    }
    if (GetVoice(this)->RegisterLocalTalker(localUserNum) != 0)
        return 0;
    talker.bHasVoice = 1;
    if (APlayerController* const controller = GetPlayerController(localUserNum))
        UpdateMuteList(localUserNum, controller);
    return GetVoice(this)->StartLocalProcessingModes(localUserNum, ChatModes, 1) == 0;
}

// 824af488
UBOOL UOnlineSubsystemLive::UnregisterLocalTalker(BYTE localUserNum)
{
    FLocalTalker& talker = LocalTalkers[localUserNum];
    if (!GameSettings || !talker.bHasVoice)
        return 1;
    const DWORD error = GetVoice(this)->UnregisterLocalTalker(localUserNum);
    talker.bHasVoice = 0;
    talker.bUseLoopback = 0;
    return error == 0;
}

// 824af518
UBOOL UOnlineSubsystemLive::RegisterRemoteTalker(FUniqueNetId playerId)
{
    if (!GameSettings || !VoiceEngine)
        return 0;
    if (!FindRemoteTalker(this, playerId)) {
        FRemoteTalker talker = {};
        talker.TalkerId = playerId;
        RemoteTalkers.AddItem(talker);
        GetVoice(this)->RegisterRemoteTalker(ToVoicePlayer(playerId), nullptr, nullptr, nullptr);
        UpdateMuteLists();
    }
    return GetVoice(this)->StartRemoteProcessingModes(ToVoicePlayer(playerId), ChatModes, 1) == 0;
}

// 824af600: kept from the console: the first talker that is not this player is taken off the list
UBOOL UOnlineSubsystemLive::UnregisterRemoteTalker(FUniqueNetId playerId)
{
    if (!GameSettings || !FindRemoteTalker(this, playerId))
        return 0;
    for (INT i = 0; i < RemoteTalkers.Num(); i++)
        if (memcmp(&RemoteTalkers(i).TalkerId, &playerId, sizeof(playerId)) != 0) {
            RemoteTalkers.Remove(i);
            break;
        }
    return GetVoice(this)->UnregisterRemoteTalker(ToVoicePlayer(playerId)) == 0;
}

UBOOL UOnlineSubsystemLive::IsLocalPlayerTalking(BYTE localUserNum) { return VoiceEngine ? GetVoice(this)->IsLocalTalking(localUserNum) : 0; } // 824af6b8
UBOOL UOnlineSubsystemLive::IsRemotePlayerTalking(FUniqueNetId playerId) { return GameSettings && VoiceEngine ? GetVoice(this)->IsRemoteTalking(ToVoicePlayer(playerId)) : 0; } // 824af6d0
UBOOL UOnlineSubsystemLive::IsHeadsetPresent(BYTE localUserNum) { return VoiceEngine ? GetVoice(this)->IsHeadsetPresent(localUserNum) : 0; } // 824af6f8

// 824af710
UBOOL UOnlineSubsystemLive::SetRemoteTalkerPriority(BYTE localUserNum, FUniqueNetId playerId, INT priority)
{
    FRemoteTalker* const talker = GameSettings ? FindRemoteTalker(this, playerId) : nullptr;
    return talker ? ChangePriority(this, talker, localUserNum, priority) : 0;
}

// 824af7a8
UBOOL UOnlineSubsystemLive::MuteRemoteTalker(BYTE localUserNum, FUniqueNetId playerId)
{
    FRemoteTalker* const talker = GameSettings ? FindRemoteTalker(this, playerId) : nullptr;
    if (!talker)
        return 0;
    talker->NumberOfMutes++;
    return ChangePriority(this, talker, localUserNum, PRIORITY_Muted);
}

// 824af848: a player on the mute list of the profile stays silent
UBOOL UOnlineSubsystemLive::UnmuteRemoteTalker(BYTE localUserNum, FUniqueNetId playerId)
{
    FRemoteTalker* const talker = GameSettings ? FindRemoteTalker(this, playerId) : nullptr;
    if (!talker)
        return 0;
    UBOOL bIsMuted = 0;
    XUserMuteListQuery(localUserNum, playerId, &bIsMuted);
    if (bIsMuted)
        return 0;
    if (talker->NumberOfMutes > 0)
        talker->NumberOfMutes--;
    return ChangePriority(this, talker, localUserNum, 0);
}

// 824af918
void UOnlineSubsystemLive::UpdateMuteLists()
{
    if (!GameSettings)
        return;
    for (DWORD user = 0; user < MAX_LocalUsers; user++) {
        APlayerController* const controller = GetPlayerController(user);
        if (LocalTalkers[user].bHasVoice && controller)
            UpdateMuteList(user, controller);
    }
}

// 824af988: the server stops sending the voice of players who are on the mute list of the profile
void UOnlineSubsystemLive::UpdateMuteList(DWORD user, APlayerController* controller)
{
    for (INT i = 0; i < RemoteTalkers.Num(); i++) {
        FRemoteTalker& talker = RemoteTalkers(i);
        FTalkerPriority& own = talker.LocalPriorities[user];
        UBOOL isMuted = 0;
        XUserMuteListQuery(user, talker.TalkerId, &isMuted);
        struct { FUniqueNetId Player; } parms = { talker.TalkerId };
        if (isMuted) {
            own.LastPriority = own.CurrentPriority;
            own.CurrentPriority = PRIORITY_Muted;
            controller->ProcessEvent(controller->FindFunctionChecked(ENGINE_ServerMutePlayer), &parms);
            talker.NumberOfMutes++;
        } else if (own.CurrentPriority == PRIORITY_Muted) {
            own.CurrentPriority = 0;
            own.LastPriority = PRIORITY_Muted;
            controller->ProcessEvent(controller->FindFunctionChecked(ENGINE_ServerUnmutePlayer), &parms);
            if (talker.NumberOfMutes > 0)
                talker.NumberOfMutes--;
        }
    }
}
