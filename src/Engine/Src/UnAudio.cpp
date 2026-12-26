// the sounds that play: the components they belong to, and which of them get a voice of the hardware.
#include "PortCensus.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "UnAnimUnwritten.h"
#include "UnAudio.h"
#include "UnClient.h"
#include "UnMap.h"
#include "UnMatrix.h"
#include "UnMisc.h"
#include "UnOutputDevices.h"
#include "UnNavigation.h"
#include "UnScript.h"
#include "UnUI.h"
#include "UnWorld.h"

extern UBOOL GExitPurge;          // 82bf7a80
FLOAT GGlobalVolumeMultiplier = 1.f; // 82bb8190

namespace {

typedef TMap<FWaveInstance*, FSoundSource*> FSourceMap;
static_assert(sizeof(FSourceMap) <= sizeof(FDynamicMap_Mirror));

FSourceMap& SourceMap(UAudioDevice* device) { return reinterpret_cast<FSourceMap&>(device->WaveInstanceSourceMap); }
FSoundSource* SourceAt(const TArray<void*>& sources, INT i) { return static_cast<FSoundSource*>(sources(i)); }

UAudioDevice* GetDevice() { return GEngine && GEngine->Client ? GEngine->Client->GetAudioDevice() : nullptr; }

// a line of speech: the dialogue groups are the ones with a share in the center voice
bool IsSpeech(const FWaveInstance& wave) { return wave.VoiceCenterChannelVolume > 0.f && !wave.bLoopingSound; }

// speech keeps its voice before anything else when more waves play than there are voices: under fire a line is among the
// quietest waves and lost its voice mid sentence. EDAY_SPEECH_AS_DISC=1: ranked by its priority alone, as the disc does
FLOAT RankOf(const FWaveInstance& wave)
{
    static const bool asDisc = std::getenv("EDAY_SPEECH_AS_DISC") != nullptr;
    return wave.PlayPriority + (!asDisc && IsSpeech(wave) ? 100.f : 0.f);
}

// when each source's wave got its voice
DOUBLE GSourceStart[64];

// a line of speech whose voice ends well before the wave's length is named with what ended it
void NoteSpeechEnd(const FSoundSource& source, INT index, const TCHAR* why, INT numWaves, INT numVoices)
{
    const FWaveInstance* const wave = source.WaveInstance;
    if (!wave || !IsSpeech(*wave) || !wave->WaveData || index >= INT(sizeof(GSourceStart) / sizeof(GSourceStart[0])))
        return;
    const FLOAT played = static_cast<FLOAT>(appSeconds() - GSourceStart[index]) * std::max(wave->Pitch, 0.5f), length = wave->WaveData->Duration;
    if (played >= length * 0.85f - 0.25f)
        return;
    GLog->Logf(TEXT("speech ended early: %s after %.2f of %.2f s: %s (%d waves for %d voices, volume %.2f, rank %.2f)"), *wave->WaveData->GetName(), played,
               length, why, numWaves, numVoices, wave->Volume, wave->PlayPriority);
}

// a looping sound that lost its voice may come back
UBOOL IsDoneWithoutVoice(const FWaveInstance& wave)
{
    return !wave.bLoopingSound && (!wave.AudioComponent || !wave.AudioComponent->bShouldRemainActiveIfDropped);
}

void RestartWaves(UAudioComponent& component)
{
    for (INT i = 0; i < component.WaveInstances.Num(); i++)
        if (FWaveInstance* const wave = component.WaveInstances(i)) {
            wave->bIsFinished = 0;
            wave->bIsRequestingRestart = 1;
        }
}

void CountOut(USoundCue& cue) { cue.CurrentPlayCount = std::max(cue.CurrentPlayCount - 1, 0); }

} // namespace

// 822e4ae0: the voice is free again and the sound hears that its wave is over
void FSoundSource::Stop()
{
    if (!WaveInstance)
        return;
    AudioDevice->FreeSources.AddUniqueItem(this);
    SourceMap(AudioDevice).Remove(WaveInstance);
    if (!WaveInstance->bAlreadyNotifiedHook) {
        WaveInstance->bIsFinished = 1;
        WaveInstance->bAlreadyNotifiedHook = 1;
        if (WaveInstance->NotifyBufferFinishedHook && WaveInstance->AudioComponent)
            WaveInstance->NotifyBufferFinishedHook->NotifyWaveInstanceFinished(WaveInstance);
    }
    WaveInstance->bIsRequestingRestart = 0;
    WaveInstance = nullptr;
}

// 822e4c70
UBOOL FSoundSource::IsGameOnly() const { return !WaveInstance || !WaveInstance->AudioComponent || !WaveInstance->AudioComponent->bNonRealtime; }

// 822e38d8
void UAudioDevice::PostEditChange(UProperty* property)
{
    InitSoundGroups();
    Super::PostEditChange(property);
}

// 822e3bf0
void UAudioDevice::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    if (!ar.ArIsCountingMemory)
        return;
    ar.CountBytes(Sources.ArrayNum * sizeof(void*), Sources.ArrayMax * sizeof(void*));
    ar.CountBytes(FreeSources.ArrayNum * sizeof(void*), FreeSources.ArrayMax * sizeof(void*));
    const FSourceMap& map = SourceMap(this);
    ar.CountBytes(map.Pairs.ArrayNum * sizeof(FSourceMap::FPair), map.Pairs.ArrayMax * sizeof(FSourceMap::FPair));
    ar.CountBytes(NameToSoundGroupMap.PairNum * (sizeof(FName) + sizeof(void*)), NameToSoundGroupMap.PairMax * (sizeof(FName) + sizeof(void*)));
    constexpr size_t propertiesSize = sizeof(FName) + sizeof(FSoundGroupProperties);
    ar.CountBytes(NameToPropagatedSoundGroupPropertiesMap.PairNum * propertiesSize, NameToPropagatedSoundGroupPropertiesMap.PairMax * propertiesSize);
}

// 822e3920
UBOOL UAudioDevice::Init()
{
    bLastRealtime = 1;
    CurrentTick = 0;
    Listeners.AddItem(FListenerStruct{});
    InitSoundGroups();
    for (FObjectIterator it(USoundNodeWave::StaticClass()); it; ++it)
        Precache(static_cast<USoundNodeWave*>(*it));
    return 1;
}

// 822e48f8
void UAudioDevice::Flush()
{
    for (INT i = 0; i < AudioComponents.Num(); i++)
        if (AudioComponents(i))
            AudioComponents(i)->Stop();
    AudioComponents.Empty();
    for (INT i = 0; i < Sources.Num(); i++)
        SourceAt(Sources, i)->Stop();
    SourceMap(this).Empty();
}

// 822e4538
void UAudioDevice::StopAllSounds(UBOOL bStopUISounds)
{
    for (INT i = 0; i < Sources.Num(); i++) {
        FSoundSource* const source = SourceAt(Sources, i);
        if (!source->IsGameOnly() && !bStopUISounds)
            continue;
        if (source->WaveInstance && source->WaveInstance->AudioComponent)
            source->WaveInstance->AudioComponent->Stop();
        source->Stop();
    }
}

// 822e45d8
void UAudioDevice::RemoveComponent(UAudioComponent* component)
{
    for (INT i = 0; i < component->WaveInstances.Num(); i++)
        if (FSoundSource* const source = SourceMap(this).FindRef(component->WaveInstances(i)))
            source->Stop();
    for (INT i = 0; i < AudioComponents.Num(); i++)
        if (AudioComponents(i) == component)
            AudioComponents.Remove(i--);
}

// 822e3e00: the waves of all sounds are collected, the most important ones get a voice
void UAudioDevice::Update(UBOOL bRealtime)
{
    CENSUS_SCOPE("game/audio", "audio device updated");
    CurrentTick++;
    // only the sounds of the menus go on in a pause
    for (INT i = 0; i < Sources.Num() && !bRealtime != !bLastRealtime; i++) {
        FSoundSource* const source = SourceAt(Sources, i);
        if (!source->IsGameOnly())
            continue;
        if (bRealtime)
            source->Play();
        else
            source->Pause();
    }
    bLastRealtime = bRealtime;

    if (bRestartFlushedSounds) {
        for (FObjectIterator it(UAudioComponent::StaticClass()); it; ++it) {
            UAudioComponent* const component = static_cast<UAudioComponent*>(*it);
            if (component->bWasFlushed) {
                AudioComponents.AddUniqueItem(component);
                component->bWasFlushed = 0;
            }
        }
        bRestartFlushedSounds = 0;
    }
    for (INT i = 0; i < Sources.Num(); i++)
        if (SourceAt(Sources, i)->IsFinished()) {
            NoteSpeechEnd(*SourceAt(Sources, i), i, TEXT("its voice ran out"), 0, MaxChannels);
            SourceAt(Sources, i)->Stop();
        }

    static DOUBLE last; // 82c12e08
    const DOUBLE now = appSeconds();
    const FLOAT deltaTime = static_cast<FLOAT>(now - last);
    last = now;
    TArray<FWaveInstance*> waves;
    // a component may take itself out
    for (INT i = AudioComponents.Num() - 1; i >= 0; i--) {
        UAudioComponent* const component = AudioComponents(i);
        if (!component)
            AudioComponents.Remove(i);
        else if (component->Scene == GWorld->Scene)
            component->UpdateWaveInstances(bRealtime || component->bNonRealtime ? deltaTime : 0.f, this, waves, Listeners);
    }

    if (waves.Num())
        std::sort(&waves(0), &waves(0) + waves.Num(), [](const FWaveInstance* a, const FWaveInstance* b) { return RankOf(*a) < RankOf(*b); });
    const INT firstActive = std::max(waves.Num() - MaxChannels, 0);
    const INT tick = static_cast<INT>(CurrentTick);
    for (INT i = firstActive; i < waves.Num(); i++)
        if (FSoundSource* const source = SourceMap(this).FindRef(waves(i)))
            source->LastUpdate = tick;
    // what is not among them loses its voice before the others need one
    for (INT i = 0; i < Sources.Num(); i++) {
        FSoundSource* const source = SourceAt(Sources, i);
        if (source->LastUpdate != tick || (source->WaveInstance && source->WaveInstance->bIsRequestingRestart)) {
            if (source->WaveInstance && source->LastUpdate != tick) {
                bool listed = false;
                for (INT k = 0; k < firstActive && !listed; k++)
                    listed = waves(k) == source->WaveInstance;
                NoteSpeechEnd(*source, i, listed ? TEXT("lost its voice to louder waves") : TEXT("stopped by the game"), waves.Num(), MaxChannels);
            }
            source->Stop();
        }
    }
    for (INT i = 0; i < firstActive; i++)
        waves(i)->bIsFinished = IsDoneWithoutVoice(*waves(i));

    for (INT i = firstActive; i < waves.Num(); i++) {
        FWaveInstance* const wave = waves(i);
        if (!bRealtime && !wave->AudioComponent->bNonRealtime)
            continue;
        if (FSoundSource* const source = SourceMap(this).FindRef(wave)) {
            source->Update();
            continue;
        }
        const INT lastFree = FreeSources.Num() - 1;
        FSoundSource* const source = SourceAt(FreeSources, lastFree);
        FreeSources.Remove(lastFree);
        if (source->Init(wave)) {
            if (const INT index = Sources.FindItem(source); index >= 0 && index < INT(sizeof(GSourceStart) / sizeof(GSourceStart[0])))
                GSourceStart[index] = appSeconds();
            SourceMap(this).Set(wave, source);
            source->Play();
        } else {
            wave->bIsFinished = IsDoneWithoutVoice(*wave);
            FreeSources.AddItem(source);
        }
    }
}

// 822e46e8
UAudioComponent* CreateAudioComponent(USoundCue* cue, void* scene, AActor* owner, UBOOL bPlay, UBOOL bStopWhenOwnerDestroyed)
{
    if (!cue || (cue->MaxConcurrentPlayCount && cue->CurrentPlayCount >= cue->MaxConcurrentPlayCount) || !GEngine || !GEngine->bUseSound)
        return nullptr;
    if (owner && (owner->bDeleteMe || (owner->ObjectFlags & RF_PendingKill)))
        return nullptr;
    UObject* const outer = owner ? static_cast<UObject*>(owner) : UObject::GObjTransientPkg;
    UAudioComponent* const component = static_cast<UAudioComponent*>(UObject::StaticConstructObject(UAudioComponent::StaticClass(), outer));
    component->SoundCue = cue;
    component->bUseOwnerLocation = owner != nullptr;
    component->bAutoPlay = 0;
    component->bAutoDestroy = bPlay != 0;
    component->bStopWhenOwnerDestroyed = bStopWhenOwnerDestroyed != 0;
    // the groups of the menus go on in a pause
    for (const FName group : {NAME_UI, NAME_OptionMusic, NAME_OptionSFX, NAME_OptionVoice})
        if (cue->SoundGroup == group)
            component->bNonRealtime = 1;
    if (owner) {
        component->ConditionalAttach(scene, owner, owner->LocalToWorld());
        owner->Components.AddItem(component);
    } else {
        component->ConditionalAttach(scene, nullptr, MatrixIdentity);
    }
    if (bPlay)
        component->Play();
    return component;
}

// 822e4d30
void UAudioComponent::Attach()
{
    Super::Attach();
    if (bAutoPlay)
        Play();
}

// 822e4de0
void UAudioComponent::Detach()
{
    Super::Detach();
    if (!Owner || bStopWhenOwnerDestroyed)
        Cleanup();
}

// 822e4d98
void UAudioComponent::FinishDestroy()
{
    Cleanup();
    Super::FinishDestroy();
}

// 822e5110
void UAudioComponent::SetParentToWorld(const FMatrix& parentToWorld) { ComponentLocation = MatrixRow(parentToWorld, 3); }

// 822e4e58
void UAudioComponent::Cleanup()
{
    if (!bWasPlaying || GExitPurge)
        return;
    if (CueFirstNode)
        CountOut(*SoundCue);
    if (UAudioDevice* const device = GetDevice())
        device->RemoveComponent(this);
    for (INT i = 0; i < WaveInstances.Num(); i++) {
        FSubtitleManager::Get().KillSubtitles(WaveInstances(i));
        delete WaveInstances(i);
    }
    InstanceParameters.Empty();
    SoundNodeData.Empty();
    SoundNodeOffsetMap.Empty();
    SoundNodeResetWaveMap.Empty();
    SoundNodeWaveMap.Empty();
    WaveInstances.Empty();
    bWasPlaying = 0;
    FadeInStartTime = FadeOutStartTime = AdjustVolumeStartTime = 0.f;
    FadeInStopTime = FadeOutStopTime = AdjustVolumeStopTime = -1.f;
    FadeInTargetVolume = FadeOutTargetVolume = AdjustVolumeTargetVolume = CurrAdjustVolumeTargetVolume = 1.f;
}

// 822e5148
void UAudioComponent::Play()
{
    if (SoundCue)
        CueFirstNode = SoundCue->FirstNode;
    if (bWasPlaying)
        RestartWaves(*this);
    else if (SoundCue)
        SoundCue->CurrentPlayCount++;
    PlaybackTime = 0.f;
    bFinished = 0;
    bWasPlaying = 1;
    if (UAudioDevice* const device = GetDevice())
        device->AudioComponents.AddUniqueItem(this);
}

// 822e5258
void UAudioComponent::Stop()
{
    if (CueFirstNode)
        CountOut(*SoundCue);
    CueFirstNode = nullptr;
    bFinished = 1;
    if (GWorld && IsDelegateSet(__OnAudioFinished__Delegate)) {
        UAudioComponent* parm = this;
        ProcessDelegate(FName(TEXT("OnAudioFinished")), &__OnAudioFinished__Delegate, &parm);
    }
    if (bAutoDestroy) {
        if (Owner)
            DetachFromAny();
        ObjectFlags |= RF_PendingKill;
    }
    Cleanup();
}

// 822e5370
void UAudioComponent::PostEditChange(UProperty* property)
{
    if (bWasPlaying)
        RestartWaves(*this);
    PlaybackTime = 0.f;
    bFinished = 0;
    SoundNodeData.Empty();
    SoundNodeOffsetMap.Empty();
    Super::PostEditChange(property);
}

// moves a volume from one value to another between two times
static FLOAT FadeVolume(FLOAT time, FLOAT start, FLOAT stop, FLOAT from, FLOAT to)
{
    return time > stop ? to : (time - start) / (stop - start) * (to - from) + from;
}

// 822e54f8: what the nodes of the cue give for this frame
void UAudioComponent::UpdateWaveInstances(FLOAT deltaTime, UAudioDevice* device, TArray<FWaveInstance*>& waves, const TArray<FListenerStruct>& listeners)
{
    if (!CueFirstNode || !SoundCue)
        return;
    PlaybackTime += deltaTime;
    CurrentVolume = CurrentPitch = 1.f;
    CurrentNotifyBufferFinishedHook = nullptr;
    CurrentUseSpatialization = CurrentUseSeamlessLooping = 0;
    CurrentLocation = bUseOwnerLocation ? ComponentLocation : Location;

    // with two players on a screen the closest one hears it, as if the sound was at the same place around the first one
    const FListenerStruct* closest = &listeners(0);
    Listener = const_cast<FListenerStruct*>(closest);
    for (INT i = 1; i < listeners.Num(); i++)
        if (SizeSquared(CurrentLocation - listeners(i).Location) < SizeSquared(CurrentLocation - closest->Location))
            closest = &listeners(i);
    const FListenerStruct& first = listeners(0);
    if (closest != &first) {
        // the two rotations are in this order in the game
        const FVector turned = TransformNormal(MakeRotationMatrix(VectorRotation(closest->Front)), CurrentLocation - closest->Location);
        CurrentLocation = first.Location + InverseTransformNormal(MakeRotationMatrix(VectorRotation(first.Front)), turned);
    }

    const FLOAT fadeIn = FadeVolume(PlaybackTime, FadeInStartTime, FadeInStopTime, 0.f, FadeInTargetVolume);
    const FLOAT fadeOut = FadeVolume(PlaybackTime, FadeOutStartTime, FadeOutStopTime, 1.f, FadeOutTargetVolume);
    const FLOAT adjusted = FadeVolume(PlaybackTime, AdjustVolumeStartTime, AdjustVolumeStopTime, CurrAdjustVolumeTargetVolume, AdjustVolumeTargetVolume);
    if (PlaybackTime > AdjustVolumeStopTime)
        CurrAdjustVolumeTargetVolume = AdjustVolumeTargetVolume;

    CurrentVolumeMultiplier = SoundCue->VolumeMultiplier * VolumeMultiplier * adjusted * fadeOut * fadeIn;
    CurrentPriorityMultiplier = PriorityMultiplier;
    CurrentPitchMultiplier = SoundCue->PitchMultiplier * PitchMultiplier;
    typedef TMap<FName, FSoundGroupProperties> FPropertiesMap;
    if (const FSoundGroupProperties* const group =
            reinterpret_cast<FPropertiesMap&>(device->NameToPropagatedSoundGroupPropertiesMap).Find(SoundCue->SoundGroup)) {
        CurrentVolumeMultiplier *= group->Volume * GGlobalVolumeMultiplier;
        CurrentPriorityMultiplier = group->Priority * PriorityMultiplier;
        CurrentVoiceCenterChannelVolume = group->VoiceCenterChannelVolume;
        CurrentVoiceRadioVolume = group->VoiceRadioVolume * CurrentVolumeMultiplier;
        CurrentSoundModeVoice = group->SoundModeVoice;
        bCurrentIsMusic = group->bIsMusic;
        bCurrentNoReverb = group->bNoReverb;
    }

    // a wave that still plays clears this
    bFinished = 1;
    if (FadeOutStopTime == -1.f || PlaybackTime <= FadeOutStopTime)
        CueFirstNode->ParseNodes(nullptr, 0, this, waves);
    if (bFinished)
        Stop();
}

static FAudioComponentParam* FindOrAddParameter(UAudioComponent& component, FName name)
{
    TArray<FAudioComponentParam>& parameters = component.InstanceParameters;
    for (INT i = 0; i < parameters.Num(); i++)
        if (parameters(i).ParamName == name)
            return &parameters(i);
    FAudioComponentParam added{};
    added.ParamName = name;
    return &parameters(parameters.AddItem(added));
}

// 822e5bc0
void UAudioComponent::SetFloatParameter(FName inName, FLOAT inFloat)
{
    if (inName != NAME_None)
        FindOrAddParameter(*this, inName)->FloatParam = inFloat;
}

// 822e5cb8
void UAudioComponent::SetWaveParameter(FName inName, USoundNodeWave* inWave)
{
    if (inName != NAME_None)
        FindOrAddParameter(*this, inName)->WaveParam = inWave;
}

// 822e5da8
UBOOL UAudioComponent::GetWaveParameter(FName inName, USoundNodeWave*& outWave) const
{
    for (INT i = 0; inName != NAME_None && i < InstanceParameters.Num(); i++)
        if (InstanceParameters(i).ParamName == inName) {
            outWave = InstanceParameters(i).WaveParam;
            return 1;
        }
    return 0;
}

// 822e60f0
void UAudioComponent::execFadeIn(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(duration);
    P_GET_FLOAT(volume);
    P_FINISH;
    if (duration >= 0.f) {
        FadeInStartTime = PlaybackTime;
        FadeInStopTime = PlaybackTime + duration;
        FadeInTargetVolume = volume;
    }
    Play();
}

// 822e61e8
void UAudioComponent::execFadeOut(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(duration);
    P_GET_FLOAT(volume);
    P_FINISH;
    if (duration <= 0.f) {
        Stop();
        return;
    }
    FadeOutStartTime = PlaybackTime;
    FadeOutStopTime = PlaybackTime + duration;
    FadeOutTargetVolume = volume;
}

// 822e62f0
void UAudioComponent::execAdjustVolume(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(duration);
    P_GET_FLOAT(volume);
    P_FINISH;
    if (duration >= 0.f) {
        AdjustVolumeStartTime = PlaybackTime;
        AdjustVolumeStopTime = PlaybackTime + duration;
        AdjustVolumeTargetVolume = volume;
    }
}

// 822a7340
void AActor::execCreateAudioComponent(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(USoundCue, cue);
    P_GET_UBOOL(bPlay);
    P_GET_UBOOL(bStopWhenOwnerDestroyed);
    P_FINISH;
    *static_cast<UAudioComponent**>(Result) = CreateAudioComponent(cue, GWorld->Scene, this, bPlay, bStopWhenOwnerDestroyed);
}
