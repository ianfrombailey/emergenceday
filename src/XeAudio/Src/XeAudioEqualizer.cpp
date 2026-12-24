#include "XeAudioEqualizer.h"

#include <algorithm>
#include <cmath>
#include <mutex>
#include <new>

namespace {

constexpr s32 ResultFail = static_cast<s32>(0x80004005);
constexpr FLOAT MaxFrequency = 24000.f, MaxGain = 42.f;
std::mutex GParameterMutex; // 82c0e8a8, a spin lock on the console

UBOOL IsFrequency(INT parameter) { return parameter != 1 && parameter != 4 && parameter != 6; }

// 824a25c8
FEqualizerSettings Blend(FLOAT amount, const FEqualizerSettings& from, const FEqualizerSettings& to)
{
    amount = amount < 0.f ? 0.f : amount >= 1.f ? 1.f : amount;
    FEqualizerSettings result;
    for (INT i = 0; i < FEqualizerSettings::Count; i++)
        result[i] = (to[i] - from[i]) * amount + from[i];
    return result;
}

} // namespace

s32 FXeEqualizer::QuerySize(const void*, u32& size)
{
    size = sizeof(FXeEqualizer);
    return 0;
}
s32 FXeEqualizer::Create(const void* context, void* memory, Xdk::XAudioCustomEffect*& effect)
{
    effect = memory ? new (memory) FXeEqualizer(const_cast<void*>(context)) : nullptr;
    return 0;
}

// 824a1ed8
FXeEqualizer::FXeEqualizer(void* context) : Context(context), Current(NormalEqualizer), Target(NormalEqualizer)
{
    SetCoefficients(Current);
}

// 824a2208
s32 FXeEqualizer::GetInfo(u8& maxInstances, u8& flags)
{
    maxInstances = 1;
    flags = 0;
    return 0;
}

// 824a2900
s32 FXeEqualizer::GetContext(void*& context)
{
    context = Context;
    return 0;
}

// 824a2220
s32 FXeEqualizer::GetParameter(u8 id, Xdk::XAudioParameterType, void* value)
{
    std::lock_guard lock(GParameterMutex);
    if (id >= FEqualizerSettings::Count)
        return ResultFail;
    *static_cast<FLOAT*>(value) = Current[id];
    return 0;
}

// 824a2378
s32 FXeEqualizer::SetParameter(u8 id, Xdk::XAudioParameterType, const void* value)
{
    s32 result = ResultFail;
    {
        std::lock_guard lock(GParameterMutex);
        if (id < FEqualizerSettings::Count) {
            const FLOAT wanted = *static_cast<const FLOAT*>(value);
            const FLOAT highest = IsFrequency(id) ? MaxFrequency : MaxGain, lowest = IsFrequency(id) ? 0.f : -MaxGain;
            if (wanted <= highest && lowest <= wanted) {
                Target[id] = wanted;
                result = 0;
            }
        }
    }
    bHasNewTarget = 1;
    return result;
}

// 824a26a8: the filters for a sound of 48000 samples a second
void FXeEqualizer::SetCoefficients(const FEqualizerSettings& settings)
{
    constexpr DOUBLE halfRadiansPerHertz = 3.14159265358979323846 / 48000.0;
    constexpr FLOAT radiansPerHertz = 1.3089969e-4f;
    const auto tangentOf = [](FLOAT frequency) { return static_cast<FLOAT>(std::tan(frequency * halfRadiansPerHertz)); };
    const auto gainOf = [](FLOAT decibels) { return static_cast<FLOAT>(std::pow(10.0, static_cast<DOUBLE>(decibels * 0.05f))); };
    const auto mixOf = [](FLOAT gain) { return (gain - 1.f) * 0.5f; };
    Current = settings;

    High.bIsOn = Current.HighGain != 0.f;
    High.Tangent = tangentOf(Current.HighFrequency);
    High.Gain = gainOf(Current.HighGain);
    High.Mix = mixOf(High.Gain);
    const FLOAT high = Current.HighGain <= 0.f ? High.Tangent * High.Gain : High.Tangent;
    High.Coefficient = (high - 1.f) / (high + 1.f);

    Peak.bIsOn = Current.PeakGain != 0.f;
    Peak.Tangent = tangentOf(Current.PeakBandwidth);
    Peak.Gain = gainOf(Current.PeakGain);
    Peak.Mix = mixOf(Peak.Gain);
    const FLOAT peak = Current.PeakGain <= 0.f ? Peak.Gain : 1.f;
    Peak.Coefficient = (Peak.Tangent - peak) / (Peak.Tangent + peak);
    Peak.Shift = (1.f - Peak.Coefficient) * -static_cast<FLOAT>(std::cos(static_cast<DOUBLE>(Current.PeakFrequency * radiansPerHertz)));

    Low.bIsOn = Current.LowGain != 0.f;
    Low.Tangent = tangentOf(Current.LowFrequency);
    Low.Gain = gainOf(Current.LowGain);
    Low.Mix = mixOf(Low.Gain);
    const FLOAT low = Current.LowGain <= 0.f ? Low.Gain : 1.f;
    Low.Coefficient = (Low.Tangent - low) / (Low.Tangent + low);
}

// 824a1ff0: changes the samples where they are. a new setting comes in over the length of the frame.
s32 FXeEqualizer::Process(Xdk::XAudioFrame* input, Xdk::XAudioFrame*)
{
    constexpr INT numSamples = Xdk::XAudioFrame::SamplesPerChannel;
    if (bNeedsReset)
        PeakInputs[0] = PeakInputs[1] = PeakOutputs[0] = PeakOutputs[1] = 0.f;
    const UBOOL bBlend = bHasNewTarget;
    const FEqualizerSettings start = Current;
    for (INT i = 0; i < numSamples; i++) {
        if (bBlend)
            SetCoefficients(Blend(i * (1.f / numSamples), start, Target));
        // all channels run through the same filter state
        for (INT channel = 0; channel < input->ChannelCount; channel++) {
            FLOAT& sample = input->Samples[channel * numSamples + i];
            if (High.bIsOn) {
                const FLOAT in = sample, state = in - High.Coefficient * HighState;
                sample = (in - (High.Coefficient * state + HighState)) * High.Mix + in;
                HighState = state;
            }
            if (Peak.bIsOn) {
                const FLOAT in = sample;
                const FLOAT out = PeakOutputs[1] * Peak.Coefficient
                    - (PeakOutputs[0] * Peak.Shift - (Peak.Shift * PeakInputs[0] - in * Peak.Coefficient + PeakInputs[1]));
                PeakInputs[1] = PeakInputs[0];
                PeakInputs[0] = in;
                PeakOutputs[1] = PeakOutputs[0];
                PeakOutputs[0] = out;
                sample = (in - out) * Peak.Mix + in;
            }
            if (Low.bIsOn) {
                const FLOAT in = sample, state = in - Low.Coefficient * LowState;
                sample = (Low.Coefficient * state + LowState + in) * Low.Mix + in;
                LowState = state;
            }
        }
    }
    if (bBlend) {
        SetCoefficients(Target);
        bHasNewTarget = 0;
    }
    return 0;
}
