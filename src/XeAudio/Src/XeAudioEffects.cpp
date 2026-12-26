#include "XeAudioEffects.h"

#include <algorithm>
#include <cmath>

#include "XeAudioEqualizer.h"

FXeAudioEffects GXeAudioEffects;

// 82083d58 and on
const FEqualizerSettings NormalEqualizer = {12000.f, 0.f, 8000.f, 1000.f, 0.f, 2000.f, 0.f};
const FEqualizerSettings DeathEqualizer = {6000.f, -20.f, 4000.f, 4000.f, -20.f, 2400.f, 1.f};
const FEqualizerSettings GrenadeEqualizer = {5500.f, -12.f, 4080.f, 2000.f, -13.f, 2400.f, -4.f};
const FEqualizerSettings CoverEqualizer = {11500.f, 1.f, 2080.f, 1700.f, -8.3f, 1300.f, 1.f};
const FEqualizerSettings RoadieRunEqualizer = {9400.f, -6.3f, 2400.f, 1800.f, -2.7f, 1400.f, 1.2f};
const FEqualizerSettings TaccomEqualizer = {10000.f, -5.4f, 5700.f, 2800.f, -5.f, 3000.f, -4.f};

namespace {

const FEqualizerSettings RadioEqualizer = {10000.f, -20.f, 2000.f, 633.f, 25.f, 500.f, -22.f};
// the ends of the dying mode, the shipped game has the same sound at both
const FEqualizerSettings DyingEqualizers[2] = {NormalEqualizer, NormalEqualizer}; // 82083d90, 82083d74

struct FReverbPreset {
    INT Room, RoomHighFrequency; // hundredths of a decibel
    FLOAT RoomRolloff, DecayTime, DecayHighFrequencyRatio;
    INT Reflections;
    FLOAT ReflectionsDelay;
    INT Reverb;
    FLOAT ReverbDelay, Diffusion, Density, HighFrequencyReference;
};
// 820838d0
const FReverbPreset ReverbPresets[] = {
    {-10000, 0, 0.f, 1.f, 0.5f, -10000, 0.02f, -10000, 0.04f, 100.f, 100.f, 5000.f}, // REVERB_Default
    {-1000, -1200, 0.f, 1.49f, 0.54f, -370, 0.007f, 1030, 0.011f, 100.f, 60.f, 5000.f}, // REVERB_Bathroom
    {-1000, -300, 0.f, 2.31f, 0.64f, -711, 0.012f, 83, 0.017f, 100.f, 100.f, 5000.f}, // REVERB_StoneRoom
    {-1000, -476, 0.f, 4.32f, 0.59f, -789, 0.02f, -289, 0.03f, 100.f, 100.f, 5000.f}, // REVERB_Auditorium
    {-1000, -500, 0.f, 3.92f, 0.7f, -1230, 0.02f, -2, 0.029f, 100.f, 100.f, 5000.f}, // REVERB_ConcertHall
    {-1000, 0, 0.f, 2.91f, 1.3f, -602, 0.015f, -302, 0.022f, 100.f, 100.f, 5000.f}, // REVERB_Cave
    {-1000, -300, 0.f, 1.49f, 0.59f, -1219, 0.007f, 441, 0.011f, 100.f, 100.f, 5000.f}, // REVERB_Hallway
    {-1000, -237, 0.f, 2.7f, 0.79f, -1214, 0.013f, 395, 0.02f, 100.f, 100.f, 5000.f}, // REVERB_StoneCorridor
    {-1000, -270, 0.f, 1.49f, 0.86f, -1204, 0.007f, -4, 0.011f, 100.f, 100.f, 5000.f}, // REVERB_Alley
    {-1000, -3300, 0.f, 1.49f, 0.54f, -2560, 0.162f, -613, 0.088f, 79.f, 100.f, 5000.f}, // REVERB_Forest
    {-1000, -800, 0.f, 1.49f, 0.67f, -2273, 0.007f, -2217, 0.011f, 50.f, 100.f, 5000.f}, // REVERB_City
    {-1000, -2500, 0.f, 1.49f, 0.21f, -2780, 0.3f, -2014, 0.1f, 27.f, 100.f, 5000.f}, // REVERB_Mountains
    {-1000, -1000, 0.f, 1.49f, 0.83f, -10000, 0.061f, 500, 0.025f, 100.f, 100.f, 5000.f}, // REVERB_Quarry
    {-1000, -2000, 0.f, 1.49f, 0.5f, -2466, 0.179f, -2514, 0.1f, 21.f, 100.f, 5000.f}, // REVERB_Plain
    {-1000, 0, 0.f, 1.65f, 1.5f, -1363, 0.008f, -1153, 0.012f, 100.f, 100.f, 5000.f}, // REVERB_ParkingLot
    {-1000, -1000, 0.f, 2.81f, 0.14f, 429, 0.014f, 648, 0.021f, 80.f, 60.f, 5000.f}, // REVERB_SewerPipe
    {-1000, -4000, 0.f, 1.49f, 0.1f, -449, 0.007f, 1700, 0.011f, 100.f, 100.f, 5000.f}, // REVERB_Underwater
    {-1000, -600, 0.f, 1.1f, 0.83f, -400, 0.005f, 500, 0.01f, 100.f, 100.f, 5000.f}, // REVERB_SmallRoom
    {-1000, -600, 0.f, 1.3f, 0.83f, -1000, 0.01f, -200, 0.02f, 100.f, 100.f, 5000.f}, // REVERB_MediumRoom
    {-1000, -600, 0.f, 1.5f, 0.83f, -1600, 0.02f, -1000, 0.04f, 100.f, 100.f, 5000.f}, // REVERB_LargeRoom
    {-1000, -600, 0.f, 1.8f, 0.7f, -1300, 0.015f, -800, 0.03f, 100.f, 100.f, 5000.f}, // REVERB_MediumHall
    {-1000, -600, 0.f, 1.8f, 0.7f, -2000, 0.03f, -1400, 0.06f, 100.f, 100.f, 5000.f}, // REVERB_LargeHall
    {-1000, -200, 0.f, 1.3f, 0.9f, 0, 0.002f, 0, 0.01f, 100.f, 75.f, 5000.f}, // REVERB_Plate
};

constexpr BYTE NumSpeakers = 6;

} // namespace

// 824a1868
FXeAudioEffect::~FXeAudioEffect()
{
    if (Voice)
        Xdk::XAudioReleaseVoice(Voice);
}

// 824a1288
void FXeAudioEffect::SetEqualizer(INT effect, const FEqualizerSettings& settings)
{
    // port: told before the new setting, so that a block never runs without an effect that is wanted
    const bool bIdle = settings.HighGain == 0.f && settings.PeakGain == 0.f && settings.LowGain == 0.f;
    if (!bIdle)
        Xdk::XAudioSetEffectsIdle(Voice, false);
    for (INT i = 0; i < FEqualizerSettings::Count; i++)
        Xdk::XAudioSetEffectParameter(Voice, static_cast<u8>(effect), static_cast<u8>(i), Xdk::XAudioParameterType::Float, &settings[i]);
    if (bIdle)
        Xdk::XAudioSetEffectsIdle(Voice, true);
}

// 824a1368
void FXeReverbEffect::Set(FLOAT volume, BYTE type)
{
    Volume = volume;
    Type = type;
    if (!Voice) {
        Xdk::XAudioChannelMapEntry entries[NumSpeakers];
        for (BYTE i = 0; i < NumSpeakers; i++)
            entries[i] = {i, i, volume};
        const Xdk::XAudioVoiceOutput output{nullptr, NumSpeakers, entries};
        Xdk::XAudioSubmixVoiceInit init{};
        init.InputChannelCount = 1;
        init.MaxOutputCount = 1;
        init.MaxChannelMapEntries = NumSpeakers;
        init.ProcessingStage = 1;
        const Xdk::XAudioEffect reverb{Xdk::XAudioEffectReverb, nullptr};
        const Xdk::XAudioEffect* const effects[] = {&reverb};
        init.EffectCount = 1;
        init.Effects = effects;
        init.OutputCount = 1;
        init.Outputs = &output;
        Xdk::XAudioCreateSubmixVoice(init, Voice);
    }
    constexpr u8 allSettings = 1;
    const Xdk::XAudioParameterData data{&ReverbPresets[Type], sizeof(FReverbPreset)};
    Xdk::XAudioSetEffectParameter(Voice, 0, allSettings, Xdk::XAudioParameterType::Data, &data);
}

// 824a14c8
void FXeReverbEffect::Fade(FLOAT amount)
{
    Xdk::XAudioEntryVolume volumes[NumSpeakers];
    for (BYTE i = 0; i < NumSpeakers; i++)
        volumes[i] = {i, Volume * amount};
    Xdk::XAudioSetOutputVolumes(Voice, volumes, NumSpeakers);
}

// 824a15a0: takes the nine channels of a source. six go to the speakers, one to the reverbs, one to the radio and the voice to the center.
FXeAudioEffect* FXeAudioEffects::CreateSoundModeEffect() const
{
    constexpr BYTE reverbChannel = 6, radioChannel = 7, voiceChannel = 8, centerSpeaker = 2, numChannels = 9;
    static constexpr Xdk::XAudioChannelMapEntry speakers[] = {
        {0, 0, 1.f}, {1, 1, 1.f}, {2, 2, 1.f}, {3, 3, 1.f}, {4, 4, 1.f}, {5, 5, 1.f}, {voiceChannel, centerSpeaker, 1.f}};
    static constexpr Xdk::XAudioChannelMapEntry reverb = {reverbChannel, 0, 1.f}, radio = {radioChannel, 0, 1.f};
    const Xdk::XAudioVoiceOutput outputs[] = {
        {nullptr, 7, speakers}, {PreviousReverb->Voice, 1, &reverb}, {CurrentReverb->Voice, 1, &reverb}, {Radio->Voice, 1, &radio}};
    Xdk::XAudioSubmixVoiceInit init{};
    init.InputChannelCount = numChannels;
    init.MaxOutputCount = 4;
    init.MaxChannelMapEntries = 7;
    init.ProcessingStage = 0;
    const Xdk::XAudioEffect equalizer{EqualizerIds[0], nullptr};
    const Xdk::XAudioEffect* const effects[] = {&equalizer};
    init.EffectCount = 1;
    init.Effects = effects;
    init.OutputCount = 4;
    init.Outputs = outputs;
    FXeAudioEffect* const effect = new FXeAudioEffect;
    Xdk::XAudioCreateSubmixVoice(init, effect->Voice);
    // port: an equalizer starts with the normal setting, which changes nothing
    Xdk::XAudioSetEffectsIdle(effect->Voice, true);
    return effect;
}

// 824a1760
FXeAudioEffect* FXeAudioEffects::CreateRadioEffect() const
{
    constexpr BYTE centerSpeaker = 2;
    static constexpr Xdk::XAudioChannelMapEntry entry = {0, centerSpeaker, 1.f};
    const Xdk::XAudioVoiceOutput output{nullptr, 1, &entry};
    Xdk::XAudioSubmixVoiceInit init{};
    init.InputChannelCount = 1;
    init.MaxOutputCount = 1;
    init.MaxChannelMapEntries = 1;
    init.ProcessingStage = 1;
    const Xdk::XAudioEffect equalizer{EqualizerIds[1], nullptr};
    const Xdk::XAudioEffect* const effects[] = {&equalizer};
    init.EffectCount = 1;
    init.Effects = effects;
    init.OutputCount = 1;
    init.Outputs = &output;
    FXeAudioEffect* const effect = new FXeAudioEffect;
    Xdk::XAudioCreateSubmixVoice(init, effect->Voice);
    effect->SetEqualizer(0, RadioEqualizer);
    return effect;
}

// 824a18d8
void FXeAudioEffects::Init()
{
    Xdk::XAudioEffectRegistration registrations[2] = {{0, FXeEqualizer::QuerySize, FXeEqualizer::Create}, {0, FXeEqualizer::QuerySize, FXeEqualizer::Create}};
    Xdk::XAudioRegisterEffects(registrations, 2);
    for (INT i = 0; i < 2; i++)
        EqualizerIds[i] = registrations[i].Id;
    PreviousReverb = new FXeReverbEffect(1.f, 0);
    CurrentReverb = new FXeReverbEffect(0.f, 0);
    Radio = CreateRadioEffect();
    for (FXeAudioEffect*& effect : SoundModes)
        effect = CreateSoundModeEffect();
}

// 824a1b00
void FXeAudioEffects::Shutdown()
{
    delete PreviousReverb;
    PreviousReverb = nullptr;
    delete CurrentReverb;
    CurrentReverb = nullptr;
    delete Radio;
    Radio = nullptr;
    for (FXeAudioEffect*& effect : SoundModes) {
        delete effect;
        effect = nullptr;
    }
    // the console fills in only the second number, not the ones it got at the start
    constexpr u8 ids[2] = {0, 1};
    Xdk::XAudioUnregisterEffects(ids, 2);
}

// 824a1c40
void FXeAudioEffects::SetReverbFade(FLOAT amount)
{
    PreviousReverb->Fade(1.f - amount);
    CurrentReverb->Fade(amount);
}

// 824a1c98
void FXeAudioEffects::SetSoundMode(INT mode)
{
    // the second mode is the dying one, it only comes with a range
    static const FEqualizerSettings* const settings[] = {
        &NormalEqualizer, nullptr, &DeathEqualizer, &GrenadeEqualizer, &CoverEqualizer, &RoadieRunEqualizer, &TaccomEqualizer};
    if (mode >= 0 && mode < 7 && settings[mode])
        SoundModes[1]->SetEqualizer(0, *settings[mode]);
}

// 824a1d98
void FXeAudioEffects::SetRangedSoundMode(FLOAT minValue, FLOAT maxValue, FLOAT value, INT mode)
{
    constexpr FLOAT smallNumber = 1.1920929e-7f;
    constexpr INT dyingMode = 1;
    FLOAT amount = 0.f;
    if (std::abs(maxValue - minValue) > smallNumber)
        amount = std::clamp(value / (maxValue - minValue), 0.f, 1.f);
    if (mode != dyingMode)
        return;
    FEqualizerSettings settings;
    for (INT i = 0; i < FEqualizerSettings::Count; i++)
        settings[i] = (DyingEqualizers[1][i] - DyingEqualizers[0][i]) * amount + DyingEqualizers[0][i];
    SoundModes[1]->SetEqualizer(0, settings);
}
