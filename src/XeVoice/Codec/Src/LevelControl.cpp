#include "CodecTypes.h"

// noise floor, voice activity and gain. the encoder only runs this when a level control is attached.

namespace VoiceCodec
{

// 8294d2f8
// gain in 1/4000 around one that brings the measured level closer to the target.
static int16_t ComputeGain(const FLevelHistogram* Histogram, int16_t TargetLevel)
{
    if (!(TargetLevel > 0)) TargetLevel = 0xb0;
    float Difference = float(TargetLevel) - Histogram->Level;
    if (Difference > 16.0f) Difference -= 16.0f;
    else if (Difference < -16.0f) Difference += 16.0f;
    else Difference = 0.0f;
    if (Difference == 0.0f) return 0;

    if (Difference < 0.0f)
    {
        float Gain = -float(std::pow(10.0, double(Difference * -0.0176470596f)));
        if (Gain < -1.05925369f) Gain = -1.05925369f;
        return int16_t(Truncate((Gain + 1.0f) * 4000.0f));
    }
    float Gain = float(std::pow(10.0, double(Difference * 0.0176470596f)));
    if (Gain > 1.05925369f) Gain = 1.05925369f;
    return int16_t(Truncate((Gain - 1.0f) * 4000.0f));
}

// 8294d440
static void AddLevel(uint8_t Level, FLevelHistogram* Histogram)
{
    constexpr float Decay = 0.96875f;
    float* Bins = Histogram->Bins;
    const int Bin = Level >> 3;
    Bins[Bin] = std::fmaf(Bins[Bin] - 1.0f, Decay, 1.0f);
    float Sum = Bins[Bin];
    for (int i = 0; i < FLevelHistogram::BinCount; ++i)
    {
        if (i == Bin) continue;
        Bins[i] *= Decay;
        Sum = Bins[i] + Sum;
    }
    const float Inverse = 1.0f / Sum;
    Histogram->Level = 0.0f;
    for (int i = 0; i < FLevelHistogram::BinCount; ++i)
        Histogram->Level = std::fmaf(float(i) * Bins[i], Inverse, Histogram->Level);
    Histogram->Level *= 8.0f;
    Histogram->IdleFrames = 0;
}

// 8294d550
static float GetLevel(const FLevelHistogram* Histogram)
{
    return Histogram->Level;
}

// 8294d558
static void FadeHistogram(FLevelHistogram* Histogram)
{
    if (Histogram->IdleFrames > 84)
    {
        Histogram->IdleFrames = 84;
    }
    else
    {
        for (int i = 0; i < FLevelHistogram::BinCount; ++i)
            Histogram->Bins[i] *= 0.991999984f;
    }
    ++Histogram->IdleFrames;
}

// 8294d5b0
static void UpdateThreshold(float Energy, FNoiseFloor* Noise)
{
    const float Floor = Noise->Energy;
    if (Floor > 160000.0f)
        Noise->Threshold = std::fmaf(std::fmaf(-Floor, 9.04394497e-08f, 3.535748f), Floor, 62071.0f);
    else
        Noise->Threshold = std::fmaf(std::fmaf(-Floor, 5.54461303e-06f, 4.04715204f), Floor, 362.0f);
    Noise->bAboveThreshold = Energy > Noise->Threshold;
}

// 8294d620
static void UpdateLoudness(float Decibels, float Level, int16_t ActiveLevel, FNoiseFloor* Noise)
{
    const float FromLevel = Level - 56.6666679f;
    const float FromActive = float(ActiveLevel) - 42.5f;
    const float Limit = FromLevel < FromActive ? FromActive : FromLevel;
    if (!Noise->bAboveThreshold || Decibels < Limit)
    {
        Noise->LoudFrames = 0;
        Noise->bLoud = 0;
        return;
    }
    ++Noise->LoudFrames;
    if (Noise->LoudFrames > 1)
    {
        Noise->LoudFrames = 1;
        Noise->bLoud = 1;
    }
    else
    {
        Noise->bLoud = 0;
    }
}

// 8294d6a8
// the floor falls fast and rises slowly.
static void UpdateNoiseFloor(float Energy, FNoiseFloor* Noise)
{
    const float Floor = Noise->Energy;
    float NewFloor;
    if (Floor < 160000.0f)
    {
        NewFloor = Floor * 1.00547004f;
        if (NewFloor < Floor + 1.125f) NewFloor = Floor + 1.125f;
    }
    else
    {
        NewFloor = Floor * (Floor < 500000.0f ? 1.00136697f : 1.00068402f);
    }

    if (Energy < Floor)
    {
        if (Noise->Updates <= 0)
        {
            const float Start = std::fmaf(Energy + 1.0f, 0.899999976f, Floor * 0.100000001f);
            if (!(Start > NewFloor)) NewFloor = Start;
        }
        float Mixed;
        if (Energy > Floor * 0.00999999978f) Mixed = std::fmaf(Floor, 0.200000003f, Energy * 0.800000012f);
        else if (Energy > Floor * 0.00100000005f) Mixed = std::fmaf(Energy, 0.699999988f, Floor * 0.300000012f);
        else if (Energy < 1.0f) Mixed = std::fmaf(Energy + 1.0f, 0.349999994f, Floor * 0.649999976f);
        else Mixed = std::fmaf(Energy, 0.600000024f, Floor * 0.400000006f);
        if (!(Mixed > NewFloor)) NewFloor = Mixed;
    }
    else if (!Noise->bAboveThreshold)
    {
        const float Mixed = std::fmaf(Floor, 0.75f, Energy * 0.25f);
        if (!(Mixed < NewFloor)) NewFloor = Mixed;
    }
    if (NewFloor > 5059644.0f) NewFloor = 5059644.0f;
    if (Noise->Updates <= 0) ++Noise->Updates;
    Noise->Energy = NewFloor;
}

// 8294d860
static int8_t UpdateActivity(float Decibels, int16_t ActiveLevel, uint16_t Hangover, FNoiseFloor* Noise)
{
    if (ActiveLevel >= 0xff) ActiveLevel = 0xff;
    if (Noise->bLoud == 1)
    {
        Noise->QuietFrames = 0;
        if (Noise->bActive == 0 && !(Decibels < float(ActiveLevel))) Noise->bActive = 1;
        return Noise->bActive;
    }
    ++Noise->QuietFrames;
    const int16_t Limit = int16_t(Truncate64(std::fmaf(Noise->HangoverScale, float(Hangover), 0.5f)));
    if (Noise->QuietFrames > Limit)
    {
        Noise->bActive = 0;
        if (Noise->QuietFrames > 0x7fbc) Noise->QuietFrames = 0x7fbc;
    }
    return Noise->bActive;
}

// 8294d930
static bool IsSpeech(const FNoiseFloor* Noise, int16_t bLevelKnown, float Voicing)
{
    return Noise->bLoud == 1 && bLevelKnown == 1 && Noise->bActive == 1 && !(Voicing < 0.449999988f);
}

// 8294b120
int UpdateLevelControl(FLevelControl* Control, float Energy, float Voicing)
{
    Control->Energy = Energy;
    Control->Voicing = Voicing;
    const float Level = GetLevel(Control->Histogram);
    const int16_t bHasTarget = Control->TargetLevel >= 0;
    if (Control->ActiveLevel == 0) Control->ActiveLevel = 1;
    if (Control->Hangover == 0) Control->Hangover = 90;

    const float Decibels = float(std::log10(double(Energy + 1.0f))) * 28.333334f;
    UpdateThreshold(Energy, Control->Noise);
    UpdateLoudness(Decibels, Level, Control->ActiveLevel, Control->Noise);
    UpdateNoiseFloor(Energy, Control->Noise);
    Control->bActive = UpdateActivity(Decibels, Control->ActiveLevel, uint16_t(Control->Hangover), Control->Noise);
    if (IsSpeech(Control->Noise, bHasTarget, Voicing))
    {
        AddLevel(uint8_t(Truncate64(Decibels + 0.5f)), Control->Histogram);
        if (Control->bComputeGain) Control->Gain = uint16_t(ComputeGain(Control->Histogram, Control->TargetLevel));
    }
    else
    {
        FadeHistogram(Control->Histogram);
    }
    return 0;
}

}
