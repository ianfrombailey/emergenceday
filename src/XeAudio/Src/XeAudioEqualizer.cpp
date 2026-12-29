#include "XeAudioEqualizer.h"

#include <algorithm>
#include <arm_neon.h>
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

// port: four samples at a time. the filters feed on their own output, so the terms of the last three are written out

// state = in - coefficient * the last state; the band is what an allpass takes away (high) or adds (low)
void RunShelf(FLOAT* samples, INT count, FLOAT coefficient, FLOAT mix, bool isHigh, FLOAT& state)
{
    const FLOAT a = -coefficient, powers[4] = {a, a * a, a * a * a, a * a * a * a};
    const float32x4_t fromLast = vld1q_f32(powers), none = vdupq_n_f32(0.f);
    float32x4_t last = vdupq_n_f32(state);
    INT i = 0;
    for (; i + 4 <= count; i += 4) {
        const float32x4_t in = vld1q_f32(samples + i);
        float32x4_t states = vmlaq_n_f32(in, vextq_f32(none, in, 3), powers[0]);
        states = vmlaq_n_f32(states, vextq_f32(none, in, 2), powers[1]);
        states = vmlaq_n_f32(states, vextq_f32(none, in, 1), powers[2]);
        states = vmlaq_lane_f32(states, fromLast, vget_high_f32(last), 1);
        const float32x4_t passed = vmlaq_n_f32(vextq_f32(last, states, 3), states, coefficient);
        const float32x4_t band = isHigh ? vsubq_f32(in, passed) : vaddq_f32(in, passed);
        vst1q_f32(samples + i, vmlaq_n_f32(in, band, mix));
        last = states;
    }
    state = vgetq_lane_f32(last, 3);
    for (; i < count; i++) {
        const FLOAT in = samples[i], now = in - coefficient * state, passed = coefficient * now + state;
        samples[i] = (isHigh ? in - passed : in + passed) * mix + in;
        state = now;
    }
}
void RunPeak(FLOAT* samples, INT count, FLOAT coefficient, FLOAT shift, FLOAT mix, FLOAT (&inputs)[2], FLOAT (&outputs)[2])
{
    // what one step leaves in the next ones
    const FLOAT h1 = -shift, h2 = h1 * h1 + coefficient, h3 = h1 * h2 + coefficient * h1, h4 = h1 * h3 + coefficient * h2;
    const FLOAT ones[4] = {h1, h2, h3, h4}, twos[4] = {coefficient, coefficient * h1, coefficient * h2, coefficient * h3};
    const float32x4_t fromOne = vld1q_f32(ones), fromTwo = vld1q_f32(twos), none = vdupq_n_f32(0.f);
    const FLOAT inStart[4] = {0.f, 0.f, inputs[1], inputs[0]}, outStart[4] = {0.f, 0.f, outputs[1], outputs[0]};
    float32x4_t lastIn = vld1q_f32(inStart), lastOut = vld1q_f32(outStart);
    INT i = 0;
    for (; i + 4 <= count; i += 4) {
        const float32x4_t in = vld1q_f32(samples + i);
        float32x4_t fed = vmlaq_n_f32(vextq_f32(lastIn, in, 2), vextq_f32(lastIn, in, 3), shift);
        fed = vmlsq_n_f32(fed, in, coefficient);
        float32x4_t out = vmlaq_n_f32(fed, vextq_f32(none, fed, 3), h1);
        out = vmlaq_n_f32(out, vextq_f32(none, fed, 2), h2);
        out = vmlaq_n_f32(out, vextq_f32(none, fed, 1), h3);
        out = vmlaq_lane_f32(out, fromOne, vget_high_f32(lastOut), 1);
        out = vmlaq_lane_f32(out, fromTwo, vget_high_f32(lastOut), 0);
        vst1q_f32(samples + i, vmlaq_n_f32(in, vsubq_f32(in, out), mix));
        lastIn = in;
        lastOut = out;
    }
    inputs[0] = vgetq_lane_f32(lastIn, 3), inputs[1] = vgetq_lane_f32(lastIn, 2);
    outputs[0] = vgetq_lane_f32(lastOut, 3), outputs[1] = vgetq_lane_f32(lastOut, 2);
    for (; i < count; i++) {
        const FLOAT in = samples[i];
        const FLOAT out = outputs[1] * coefficient - (outputs[0] * shift - (shift * inputs[0] - in * coefficient + inputs[1]));
        inputs[1] = inputs[0], inputs[0] = in;
        outputs[1] = outputs[0], outputs[0] = out;
        samples[i] = (in - out) * mix + in;
    }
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

// 824a26a8: the filters. the disc's are for 48000 samples a second, a port may mix at another rate
void FXeEqualizer::SetCoefficients(const FEqualizerSettings& settings)
{
    static const u32 rate = Xdk::XAudioGetMixRate();
    static const DOUBLE halfRadiansPerHertz = 3.14159265358979323846 / rate;
    static const FLOAT radiansPerHertz = rate == 48000 ? 1.3089969e-4f : static_cast<FLOAT>(2. * halfRadiansPerHertz);
    // (a corner has to stay under half the rate)
    static const FLOAT highest = static_cast<FLOAT>(rate) * 0.47f;
    const auto tangentOf = [](FLOAT frequency) { return static_cast<FLOAT>(std::tan((frequency < highest ? frequency : highest) * halfRadiansPerHertz)); };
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
    Peak.Shift = (1.f - Peak.Coefficient) * -static_cast<FLOAT>(std::cos(static_cast<DOUBLE>((Current.PeakFrequency < highest ? Current.PeakFrequency : highest) * radiansPerHertz)));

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
    // port: a setting that comes in moves on once in 16 samples, its curves cost more than the filters do
    constexpr INT step = 16;
    const INT channels = input->ChannelCount;
    for (INT from = 0; from < numSamples; from += bBlend ? step : numSamples) {
        const INT count = bBlend ? step : numSamples;
        if (bBlend)
            SetCoefficients(Blend((from + step * 0.5f) * (1.f / numSamples), start, Target));
        if (!High.bIsOn && !Peak.bIsOn && !Low.bIsOn)
            continue;
        // all channels run through the same filter state, a sample of each in turn: one run of numbers for each filter
        alignas(16) static FLOAT run[numSamples * 16 + 4];
        const INT total = count * channels;
        for (INT channel = 0; channel < channels; channel++) {
            const FLOAT* const samples = input->Samples + channel * numSamples + from;
            for (INT i = 0; i < count; i++)
                run[i * channels + channel] = samples[i];
        }
        if (High.bIsOn)
            RunShelf(run, total, High.Coefficient, High.Mix, true, HighState);
        if (Peak.bIsOn)
            RunPeak(run, total, Peak.Coefficient, Peak.Shift, Peak.Mix, PeakInputs, PeakOutputs);
        if (Low.bIsOn)
            RunShelf(run, total, Low.Coefficient, Low.Mix, false, LowState);
        for (INT channel = 0; channel < channels; channel++) {
            FLOAT* const samples = input->Samples + channel * numSamples + from;
            for (INT i = 0; i < count; i++)
                samples[i] = run[i * channels + channel];
        }
    }
    if (bBlend) {
        SetCoefficients(Target);
        bHasNewTarget = 0;
    }
    return 0;
}
