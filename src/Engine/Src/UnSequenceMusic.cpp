// the kismet actions that change the music. a bank variable holds tracks, each for one kind of situation.
#include "UnNavigation.h"
#include "UnAnimUnwritten.h"

namespace {

USequence* GetLevelSequence()
{
    const ULevel* const level = GWorld->PersistentLevel;
    return level->GameSequences.Num() > 0 ? level->GameSequences(0) : nullptr;
}

// 824ce1c0, 824ce2a8, 824ce390: the first variable of the link with the description, when it has the class
template <class T>
T* FindLinkedVariable(const USequenceOp* op, const TCHAR* description)
{
    for (INT i = 0; i < op->VariableLinks.Num(); i++) {
        const FSeqVarLink& link = op->VariableLinks(i);
        if (link.LinkedVariables.Num() > 0 && link.LinkDesc == description)
            return Cast<T>(link.LinkedVariables(0));
    }
    return nullptr;
}

// 824cd418
USeqVar_MusicTrackBank* FindTrackBank(FName name)
{
    USequence* const root = GetLevelSequence();
    if (!root)
        return nullptr;
    TArray<USequenceVariable*> variables;
    root->FindNamedVariables(name, 0, variables, 1);
    return variables.Num() > 0 ? Cast<USeqVar_MusicTrackBank>(variables(0)) : nullptr;
}

USeqVar_MusicTrackBank* GetTrackBank(const USequenceOp* op, FName name)
{
    USeqVar_MusicTrackBank* const linked = FindLinkedVariable<USeqVar_MusicTrackBank>(op, TEXT("MusicTrackBank"));
    return linked ? linked : FindTrackBank(name);
}

// 824cd5a8
const FMusicTrackStruct* FindTrack(const USeqVar_MusicTrackBank* bank, FName type)
{
    for (INT i = 0; bank && i < bank->MusicTrackBank.Num(); i++)
        if (bank->MusicTrackBank(i).TrackType == type)
            return &bank->MusicTrackBank(i);
    return nullptr;
}

template <class T>
void SendToPlayers(FName event, T parms)
{
    for (AController* controller = GWorld->GetWorldInfo()->ControllerList; controller; controller = controller->NextController)
        if (APlayerController* const player = controller->GetAPlayerController())
            player->ProcessEvent(player->FindFunctionChecked(event), &parms);
}

// 824ce430
void CrossFadeForPlayers(USeqAct_CrossFadeMusicTracks* action, const FMusicTrackStruct& track)
{
    struct FParms {
        USeqAct_CrossFadeMusicTracks* Action;
        FMusicTrackStruct Track;
    };
    SendToPlayers(ENGINE_ClientCrossFadeMusicTrack, FParms{action, track});
}

FLOAT GetLastLinkedFloat(USequenceOp* op, const TCHAR* description)
{
    TArray<FLOAT*> values;
    op->GetFloatVars(values, description);
    return values.Num() > 0 ? *values(values.Num() - 1) : 0.f;
}

void FadeOut(UAudioComponent* sound, FLOAT duration, FLOAT volume)
{
    sound->FadeOutStartTime = sound->PlaybackTime;
    sound->FadeOutStopTime = sound->PlaybackTime + duration;
    sound->FadeOutTargetVolume = volume;
}

} // namespace

// 824cd4c0
void USeqAct_CrossFadeMusicTracks::CrossFadeTrack(const FMusicTrackStruct& trackToPlay)
{
    if (!trackToPlay.TheSoundCue)
        return;
    UAudioComponent* const sound = CreateAudioComponent(trackToPlay.TheSoundCue, GWorld->Scene, nullptr, 0, 0);
    if (!sound)
        return;
    sound->bAutoDestroy = 1;
    sound->bShouldRemainActiveIfDropped = 1;
    sound->bCurrentIsMusic = 1;
    const FMusicTrackParamStruct& params = trackToPlay.Params;
    if (params.FadeInTime >= 0.f) {
        sound->FadeInStartTime = sound->PlaybackTime;
        sound->FadeInStopTime = sound->PlaybackTime + params.FadeInTime;
        sound->FadeInTargetVolume = params.FadeInVolumeLevel;
    }
    sound->Play();
    if (CurrPlayingTrack) {
        if (params.FadeOutTime > 0.f)
            FadeOut(CurrPlayingTrack, params.FadeOutTime, params.FadeOutVolumeLevel);
        else
            CurrPlayingTrack->Stop();
    }
    CurrTrackType = trackToPlay.TrackType;
    CurrPlayingTrack = sound;
}

// 8224b758: a track that plays already goes on
void USeqAct_CrossFadeMusicTracks::execCrossFadeTrack(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT_REF(FMusicTrackStruct, TrackToPlay);
    P_FINISH;
    if (CurrPlayingTrack && CurrPlayingTrack->SoundCue && TrackToPlay->TheSoundCue
        && TrackToPlay->TheSoundCue->GetPathName() == *CurrPlayingTrack->SoundCue->GetPathName())
        return;
    CrossFadeTrack(*TrackToPlay);
    CurrTrackType = TrackToPlay->TrackType;
}

// 824ce010 with 824cdeb8: the actions of the level's own sequence
void USeqAct_CrossFadeMusicTracks::StopAllMusicManagerSounds()
{
    const USequence* root = GetLevelSequence();
    while (root->ParentSequence)
        root = root->ParentSequence;
    for (INT i = 0; i < root->SequenceObjects.Num(); i++) {
        USeqAct_CrossFadeMusicTracks* const action = Cast<USeqAct_CrossFadeMusicTracks>(root->SequenceObjects(i));
        if (!action || !action->CurrPlayingTrack)
            continue;
        FadeOut(action->CurrPlayingTrack, 0.1f, 0.f);
        action->CurrPlayingTrack = nullptr;
    }
}

// 824cd800: the second version has no targets
void USeqAct_CrossFadeMusicTracks::UpdateObject()
{
    Super::UpdateObject();
    if (ObjClassVersion != 2)
        return;
    for (INT i = VariableLinks.Num() - 1; i >= 0; i--)
        if (VariableLinks(i).PropertyName == FName(TEXT("Targets")))
            VariableLinks.Remove(i);
}

// 824cd8b8: inputs for a track of the bank, a track of its own, silence and the volume
void USeqAct_CrossFadeMusicTracks::Activated()
{
    const auto hasImpulse = [this](INT index) { return index < InputLinks.Num() && InputLinks(index).bHasImpulse; };
    if (hasImpulse(0)) {
        const USeqVar_String* const type = FindLinkedVariable<USeqVar_String>(this, TEXT("TrackTypeToFadeTo"));
        const USeqVar_MusicTrackBank* const bank = GetTrackBank(this, TrackBankName);
        if (type && bank)
            if (const FMusicTrackStruct* const track = FindTrack(bank, FName(*type->StrValue)))
                CrossFadeForPlayers(this, *track);
    } else if (hasImpulse(1)) {
        if (const USeqVar_MusicTrack* const custom = FindLinkedVariable<USeqVar_MusicTrack>(this, TEXT("CustomMusicTrack")))
            CrossFadeForPlayers(this, custom->MusicTrack);
    } else if (hasImpulse(2)) {
        // the console sends what is on the stack when the bank does not have the track
        const FMusicTrackStruct* const track = FindTrack(GetTrackBank(this, TrackBankName), CurrTrackType);
        struct FParms {
            USeqAct_CrossFadeMusicTracks* Action;
            FLOAT FadeOutTime;
            FLOAT FadeOutVolumeLevel;
        };
        SendToPlayers(ENGINE_ClientFadeOutMusicTrack, FParms{this, track ? track->Params.FadeOutTime : 0.f, track ? track->Params.FadeOutVolumeLevel : 0.f});
    }
    if (hasImpulse(3)) {
        AdjustVolumeDuration = GetLastLinkedFloat(this, TEXT("AdjustVolumeDuration"));
        AdjustVolumeLevel = GetLastLinkedFloat(this, TEXT("AdjustVolumeLevel"));
        struct FParms {
            USeqAct_CrossFadeMusicTracks* Action;
            FLOAT Duration;
            FLOAT Level;
        };
        SendToPlayers(ENGINE_ClientAdjustMusicTrackVolume, FParms{this, AdjustVolumeDuration, AdjustVolumeLevel});
    }
}

// 824cdde0 with 824cd6d0: puts a track into the bank, in place of the one of its kind
void USeqAct_SetMusicTrack::Activated()
{
    USeqVar_MusicTrackBank* const bank = GetTrackBank(this, TrackBankName);
    const USeqVar_MusicTrack* const variable = bank ? FindLinkedVariable<USeqVar_MusicTrack>(this, TEXT("MusicTrack")) : nullptr;
    if (!variable)
        return;
    const FMusicTrackStruct& track = variable->MusicTrack;
    TArray<FMusicTrackStruct>& tracks = bank->MusicTrackBank;
    for (INT i = 0; i < tracks.Num(); i++)
        if (tracks(i).TrackType == track.TrackType) {
            tracks(i) = track;
            return;
        }
    tracks.AddItem(track);
}
