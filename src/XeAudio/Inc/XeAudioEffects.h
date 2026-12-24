// the voices that all sounds run through: an equalizer for each sound mode, two reverbs and a radio.
#pragma once

#include "UnObjBase.h"
#include "XeAudioXdk.h"

// a shelf at each end and a peak between them
struct FEqualizerSettings {
    FLOAT HighFrequency, HighGain;                 // 0x00
    FLOAT PeakFrequency, PeakBandwidth, PeakGain;  // 0x08
    FLOAT LowFrequency, LowGain;                   // 0x14

    static constexpr INT Count = 7;
    FLOAT& operator[](INT i) { return (&HighFrequency)[i]; }
    const FLOAT& operator[](INT i) const { return (&HighFrequency)[i]; }
};
static_assert(sizeof(FEqualizerSettings) == FEqualizerSettings::Count * sizeof(FLOAT));

class FXeAudioEffect {
public:
    FXeAudioEffect() = default;
    FXeAudioEffect(const FXeAudioEffect&) = delete;
    FXeAudioEffect& operator=(const FXeAudioEffect&) = delete;
    virtual ~FXeAudioEffect(); // 824a1868

    Xdk::XAudioVoice* Voice = nullptr; // 0x04

    void SetEqualizer(INT effect, const FEqualizerSettings& settings); // 824a1288
};

class FXeReverbEffect final : public FXeAudioEffect {
public:
    FXeReverbEffect(FLOAT volume, BYTE type) { Set(volume, type); }
    void Set(FLOAT volume, BYTE type); // 824a1368
    void Fade(FLOAT amount);           // 824a14c8

    INT Type = 0;       // 0x08
    FLOAT Volume = 0.f; // 0x0c
};

// 82c0ceb0
class FXeAudioEffects {
public:
    static constexpr INT NumSoundModeVoices = 2;

    void Init();                    // 824a18d8
    void Shutdown();                // 824a1b00
    void SetReverbFade(FLOAT amount); // 824a1c40, 1 is the current reverb and 0 the one before it
    void SetSoundMode(INT mode);    // 824a1c98
    void SetRangedSoundMode(FLOAT minValue, FLOAT maxValue, FLOAT value, INT mode); // 824a1d98

    FXeReverbEffect* PreviousReverb = nullptr;           // 0x00
    FXeReverbEffect* CurrentReverb = nullptr;            // 0x04
    FXeAudioEffect* Radio = nullptr;                     // 0x08
    FXeAudioEffect* SoundModes[NumSoundModeVoices] = {}; // 0x0c, the second one is what the modes change
    BYTE EqualizerIds[2] = {};                           // 0x14, for the sound modes and for the radio

private:
    FXeAudioEffect* CreateSoundModeEffect() const; // 824a15a0
    FXeAudioEffect* CreateRadioEffect() const;     // 824a1760
};
extern FXeAudioEffects GXeAudioEffects;

extern const FEqualizerSettings NormalEqualizer, DeathEqualizer, GrenadeEqualizer, CoverEqualizer, RoadieRunEqualizer, TaccomEqualizer;
