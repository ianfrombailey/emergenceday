#include "XeAudioDevice.h"

#include <algorithm>

#include "Crt.h"
#include "EngineXdk.h"
#include "UnMemory.h"
#include "UnMisc.h"
#include "UnNames.h"
#include "UnOutputDevice.h"
#include "UnInit.h"
#include "UnParse.h"
#include "UnScript.h"
#include "UnUserMusic.h"
#include "UnWorld.h"
#include "XeAudioEffects.h"

IMPLEMENT_CLASS(UXeAudioDevice)

FUserMusicControl GUserMusicControl;

// for listening to one part of the mix at a time
FLOAT GDryVolume = 1.f;         // 82bb7014
FLOAT GReverbVolume = 1.f;      // 82bb7018
FLOAT GRadioVolume = 1.f;       // 82bb701c
FLOAT GCenterVoiceVolume = 1.f; // 82bb7020

// 824a1e60
void FUserMusicControl::Update()
{
    if (!bIsUserMusicAllowed) {
        if (bIsMoviePlaying || NumGameTracks)
            return;
        Xdk::RestoreUserMusic();
        bIsUserMusicAllowed = 1;
    } else {
        if (!bIsMoviePlaying && NumGameTracks < 1)
            return;
        Xdk::OverrideUserMusic();
        bIsUserMusicAllowed = 0;
    }
}

// 8249efd8
void UXeAudioDevice::StaticConstructor()
{
    UProperty::NewNative<UIntProperty>(Class, TEXT("PermanentMemoryTotalSize"), OffsetIn(this, &PermanentMemoryTotalSize), CPF_Config, TEXT("XeAudio"));
}

// 8249f068
void UXeAudioDevice::Teardown()
{
    Flush();
    FXeSoundSource::ReleaseEnds(nullptr, 1);
    for (INT i = 0; i < Sources.Num(); i++)
        delete static_cast<FXeSoundSource*>(Sources(i));
    Sources.Empty();
    FreeSources.Empty();
    GXeAudioEffects.Shutdown();
    Xdk::XAudioShutDown();
}

// 8249f1a8
void UXeAudioDevice::FinishDestroy()
{
    if (!(ObjectFlags & RF_ClassDefaultObject))
        Teardown();
    Super::FinishDestroy();
}

// 8249f200
UBOOL UXeAudioDevice::Init()
{
    if (MaxChannels <= 0)
        return 0;
    GXeAudioEffects.Init();
    for (INT i = 0; i < MaxChannels; i++) {
        FSoundSource* const source = new FXeSoundSource(this);
        Sources.AddItem(source);
        FreeSources.AddItem(source);
    }
    if (!Sources.Num())
        return 0;
    if (PermanentMemoryTotalSize) {
        PermanentMemoryFreeSize = PermanentMemoryTotalSize;
        if (!GMalloc)
            appCreateMalloc();
        INT size;
        PermanentMemory = Xdk::GetSoundMemory(size);
        if (!PermanentMemory || size < PermanentMemoryTotalSize)
            PermanentMemory = static_cast<BYTE*>(GMalloc->PhysicalAlloc(PermanentMemoryTotalSize, 0));
    }
    LastReverbFade = 0.f;
    NextResourceID = 1;
    ReverbFadeStartTime = appSeconds();
    Super::Init();
    return 1;
}

// 8249f438: 1 when the current reverb has fully come in
FLOAT UXeAudioDevice::GetReverbFade() const
{
    constexpr FLOAT minFadeTime = 0.01f;
    const FLOAT fadeTime = std::max(CurrentReverbSettings.FadeTime, minFadeTime);
    return static_cast<FLOAT>((appSeconds() - ReverbFadeStartTime) / fadeTime);
}

// 8249f4c8
void UXeAudioDevice::Update(UBOOL bRealtime)
{
    Super::Update(bRealtime);
    FXeSoundSource::ReleaseEnds(nullptr);
    constexpr FLOAT fadeIsDone = 3.f, fadeIsOpen = 2.f;
    FLOAT fade = GetReverbFade();
    if (fade <= 1.f) {
        LastReverbFade = fade;
        GXeAudioEffects.SetReverbFade(fade);
    } else if (LastReverbFade <= fadeIsOpen) {
        LastReverbFade = fadeIsDone;
        GXeAudioEffects.SetReverbFade(1.f);
    }

    const FListenerStruct& listener = Listeners(0);
    const FVector &up = listener.Up, &right = listener.Right;
    const FVector back{up.Y * right.Z - up.Z * right.Y, up.Z * right.X - up.X * right.Z, up.X * right.Y - up.Y * right.X};
    InverseListenerTransform = MatrixInverse(FMatrix{
        {up.X, up.Y, up.Z, 0.f},
        {right.X, right.Y, right.Z, 0.f},
        {back.X, back.Y, back.Z, 0.f},
        {listener.Location.X, listener.Location.Y, listener.Location.Z, 1.f},
    });
}

// 8249f638
void UXeAudioDevice::FreeResource(USoundNodeWave* wave)
{
    if (!wave->ResourceID)
        return;
    FXeSoundBuffer* const buffer = WaveBufferMap.FindRef(wave->ResourceID);
    // port: a voice may still read the wave when the collector takes the two in one go
    const FSoundStopReason reason(TEXT("its wave was collected"));
    for (INT i = 0; buffer && i < Sources.Num(); i++)
        static_cast<FXeSoundSource*>(Sources(i))->StopIfPlaying(buffer);
    // (after the sources: one that stops can leave the end of its line to play on)
    FXeSoundSource::ReleaseEnds(buffer);
    for (INT i = Buffers.Num() - 1; i >= 0; i--)
        if (Buffers(i) == buffer)
            Buffers.Remove(i);
    delete buffer;
}

// 8249fda0
void UXeAudioDevice::SetSoundMode(INT mode) { GXeAudioEffects.SetSoundMode(mode); }

// 8249fdb0: going back to the reverb that is still fading out starts where the fade is
void UXeAudioDevice::SetReverb(const FReverbSettings& previous)
{
    FLOAT fade = 0.f;
    if (previous.ReverbType == CurrentReverbSettings.ReverbType)
        fade = 1.f - std::clamp(GetReverbFade(), 0.f, 1.f);
    GXeAudioEffects.PreviousReverb->Set(PreviousReverbSettings.Volume, PreviousReverbSettings.ReverbType);
    GXeAudioEffects.CurrentReverb->Set(CurrentReverbSettings.Volume, CurrentReverbSettings.ReverbType);
    GXeAudioEffects.SetReverbFade(fade);
    ReverbFadeStartTime = appSeconds() - CurrentReverbSettings.FadeTime * fade;
}

// 8249f720
UBOOL UXeAudioDevice::Exec(const TCHAR* cmd, FOutputDevice& ar)
{
    if (ParseCommand(&cmd, TEXT("LISTSOUNDS"))) {
        ar.Logf(TEXT("Uploaded sound resources:"));
        for (INT i = 0; i < Buffers.Num(); i++)
            ar.Logf(TEXT("%5i KByte %s"), Buffers(i)->GetSize() / 1024, *Buffers(i)->ResourceName);
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("SETSOUNDMODE"))) {
        SetSoundMode(appAtoi(cmd));
        return 0;
    }
    if (ParseCommand(&cmd, TEXT("SETRANGEDSOUNDMODE"))) {
        FLOAT range[3] = {0.f, 1.f, 0.f};
        const INT mode = appAtoi(*ParseToken(&cmd, 0));
        for (FLOAT& value : range) {
            const FString word = ParseToken(&cmd, 0);
            if (!word.Len())
                break;
            value = static_cast<FLOAT>(CrtWtof(*word));
        }
        GXeAudioEffects.SetRangedSoundMode(range[0], range[1], range[2], mode);
        return 1;
    }

    const struct {
        const TCHAR* Command;
        const FEqualizerSettings* Settings;
    } soundModes[] = {
        {TEXT("SOUNDMODENORMAL"), &NormalEqualizer},       {TEXT("SOUNDMODEDYINGHI"), nullptr},
        {TEXT("SOUNDMODEDYINGLO"), nullptr},               {TEXT("SOUNDMODEDEATH"), &DeathEqualizer},
        {TEXT("SOUNDMODEGRENADE"), &GrenadeEqualizer},     {TEXT("SOUNDMODECOVER"), &CoverEqualizer},
        {TEXT("SOUNDMODEROADIERUN"), &RoadieRunEqualizer}, {TEXT("SOUNDMODETACCOM"), &TaccomEqualizer},
    };
    for (INT i = 0; i < 8; i++) {
        if (!ParseCommand(&cmd, soundModes[i].Command))
            continue;
        constexpr INT dyingHigh = 1;
        if (soundModes[i].Settings)
            GXeAudioEffects.SoundModes[1]->SetEqualizer(0, *soundModes[i].Settings);
        else
            GXeAudioEffects.SetRangedSoundMode(0.f, 1.f, i == dyingHigh ? 1.f : 0.f, 1);
        return 1;
    }

    FLOAT* const volumes[] = {&GDryVolume, &GReverbVolume, &GRadioVolume, &GCenterVoiceVolume};
    if (ParseCommand(&cmd, TEXT("RESETVOLUMES"))) {
        for (FLOAT* const volume : volumes)
            *volume = 1.f;
        return 1;
    }
    static const TCHAR* const toggles[] = {TEXT("TOGGLEDRYAUDIO"), TEXT("TOGGLEREVERB"), TEXT("TOGGLERADIO"), TEXT("TOGGLECENTERVOICE")};
    static const TCHAR* const isolates[] = {TEXT("ISOLATEDRYAUDIO"), TEXT("ISOLATEREVERB"), TEXT("ISOLATERADIO"), TEXT("ISOLATECENTERVOICE")};
    for (INT i = 0; i < 4; i++) {
        if (ParseCommand(&cmd, toggles[i])) {
            *volumes[i] = *volumes[i] == 0.f ? 1.f : 0.f;
            // the last two are passed on to the others who take commands
            return i < 2;
        }
        if (ParseCommand(&cmd, isolates[i])) {
            for (INT j = 0; j < 4; j++)
                *volumes[j] = i == j ? 1.f : 0.f;
            return 1;
        }
    }
    return 0;
}

// part of 82218568
void AutoInitializeRegistrantsXeAudio() { UXeAudioDevice::StaticClass(); }
