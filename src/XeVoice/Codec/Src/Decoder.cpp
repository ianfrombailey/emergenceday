#include "DecoderTypes.h"

// sum of harmonics: noise is made of harmonics with random phases above a voicing limit.

namespace VoiceCodec
{

// 8294bbc0
void GetBits(FBitCursor& Cursor, uint8_t* Value, int BitCount)
{
    const auto NextByte = [&Cursor] { if (++*Cursor.Byte >= Cursor.Capacity) *Cursor.Byte = 0; };
    const int Mask = (1 << BitCount) - 1;
    const int First = *Cursor.Bit;
    const int End = First + BitCount;
    const uint8_t Low = uint8_t(Cursor.Bits[*Cursor.Byte] >> First);
    if (End < 8)
    {
        *Value = Low & Mask;
        *Cursor.Bit = uint8_t(End);
        return;
    }
    NextByte();
    const int Taken = 8 - First;
    *Value = uint8_t((Cursor.Bits[*Cursor.Byte] & (Mask >> Taken)) << Taken | Low);
    *Cursor.Bit = uint8_t(End - 8);
}

// 8294c190
static int CreateHarmonicPhase(FHarmonicPhase** Phase)
{
    if (!Phase) return 1;
    *Phase = nullptr;
    FHarmonicPhase* New = static_cast<FHarmonicPhase*>(Callbacks.Allocate(1, sizeof(FHarmonicPhase)));
    if (!New) return 1;
    *Phase = New;
    New->LastSpacing = 5.0f;
    return 0;
}

// 82945ae8
int16_t CreateDecoderState(FDecoderState** Out)
{
    if (!Out) return 1;
    *Out = nullptr;
    FDecoderState* State = static_cast<FDecoderState*>(Callbacks.Allocate(1, sizeof(FDecoderState)));
    if (!State) return 1;
    *Out = State;
    *State = {};
    State->OutputScale = 1.0f;
    State->OutputPeak = 32767.0f;
    State->PitchFactor = 1.0f;
    State->SpectrumStretch = 1.0f;
    State->PitchScale = 1.0f;
    State->VoicingScale = 1.0f;
    State->bFrameDone = 1;
    State->Seed = 1;
    State->LastPitch = 100.0f;
    const auto AllocateFloats = [](size_t Count) { return static_cast<float*>(Callbacks.Allocate(Count, sizeof(float))); };
    if (!(State->Envelope = static_cast<FEnvelope*>(Callbacks.Allocate(1, sizeof(FEnvelope))))) return 1;
    if (!(State->Overlap = AllocateFloats(80))) return 1;
    if (!(State->LastLogAmplitude = AllocateFloats(EnvelopeBins))) return 1;
    if (!(State->LastPhase = AllocateFloats(EnvelopeBins))) return 1;
    if (!(State->HarmonicPhases = AllocateFloats(102))) return 1;
    if (!(State->HarmonicAmplitudes = AllocateFloats(104))) return 1;
    return CreateHarmonicPhase(&State->Phase) != 0;
}

// 82945cb8
int FreeDecoderState(FDecoderState** Handle)
{
    FDecoderState* State = *Handle;
    if (!State) return 0;
    void* const Blocks[] = { State->Envelope, State->Phase, State->LastLogAmplitude, State->LastPhase, State->HarmonicPhases, State->HarmonicAmplitudes, State->Overlap };
    for (void* Block : Blocks)
        if (Block) Callbacks.Free(Block);
    Callbacks.Free(State);
    return 0;
}

// 82945700
static void DequantizeFrame(const FDecoderState* State, const int32_t* Parameters, FSpeechFrame* Frame)
{
    const int bUseNew = Parameters[1] & 8;
    const float Voicing = GetLevel(VoicingLevels, 8, Parameters[1] - bUseNew);
    Frame->Voicing = Voicing;
    Frame->MidVoicing = bUseNew ? Voicing : State->LastVoicing;

    const float Frequency = SampleRate / DequantizePitch(Parameters[2]) * State->PitchScale;
    float Pitch = SampleRate / std::fmaf(Frequency, State->PitchFactor, State->PitchOffset);
    if (Pitch < MinPitch) Pitch = MinPitch;
    if (Pitch > MaxPitch) Pitch = MaxPitch;
    Frame->Pitch = Pitch;
    Frame->MidPitch = FindMiddlePitch(State->LastPitch, Pitch, State->LastVoicing, Voicing);
    Frame->Gain = GetLevel(GainLevels, 64, Parameters[0]);
    DequantizeShape(Parameters + 3, Frame->Shape, ShapeCount, Voicing);
    Frame->Voicing *= State->VoicingScale;
}

// 8294d970
// deepens the valleys between the formants and keeps the maximum.
static void SharpenEnvelope(float* LogAmplitude, float Gain, const float* Reflection)
{
    int Index;
    float OldMaximum, NewMaximum;
    FindMaximum(LogAmplitude, 64, &Index, &OldMaximum);
    float Product = 1.0f;
    for (int i = 1; i < ShapeCount; ++i)
        Product *= std::fmaf(-Reflection[i], Reflection[i], 1.0f);
    const float Level = std::fmaf(-ApproximateLog2(Product), 0.5f, Gain);

    // the tilt that the first coefficient alone gives, at five points.
    const float Sum = std::fmaf(Reflection[0], Reflection[0], 1.0f);
    const float Slope = Reflection[0] * -2.0f;
    float Tilt[5];
    for (int i = 0; i < 5; ++i)
        Tilt[i] = std::fmaf(-ApproximateLog2(std::fmaf(CosineTable[i * 32], Slope, Sum)), 0.5f, Level);

    for (int i = 1; i < 64; ++i)
    {
        const int Part = i >> 4;
        const float Smooth = std::fmaf(Tilt[Part + 1] - Tilt[Part], float(i & 15) * 0.0625f, Tilt[Part]);
        float Change = (LogAmplitude[i] - Smooth) * 0.5f;
        if (Change > 0.263034403f) Change = 0.263034403f;
        if (!(Change > -1.0f)) Change = -1.0f;
        if (i < 16) Change = float(i) * 0.0625f * Change;
        LogAmplitude[i] += Change;
    }
    FindMaximum(LogAmplitude, 64, &Index, &NewMaximum);
    for (int i = 0; i < 64; ++i)
        LogAmplitude[i] += OldMaximum - NewMaximum;
}

// 8294b748
static void BuildEnvelope(const float* Shape, FEnvelope* Envelope, float Gain, float Stretch, uint16_t Shift, uint16_t Start, FDecodedSpectrum* Spectrum)
{
    float Reflection[ShapeCount];
    for (int i = 0; i < ShapeCount; ++i)
        Reflection[i] = SineTable[Truncate(std::fmaf(Shape[i], 40.7436638f, 0.5f)) & 0xff];

    float Buffers[2][ShapeCount + 1];
    float* Lpc = Buffers[0];
    float* Next = Buffers[1];
    Lpc[0] = Next[0] = 1.0f;
    for (int i = 0; i < ShapeCount; ++i)
    {
        Next[i + 1] = -Reflection[i];
        for (int j = 1; j <= i; ++j)
            Next[j] = std::fmaf(-Lpc[i + 1 - j], Reflection[i], Lpc[j]);
        std::swap(Lpc, Next);
    }
    for (int i = 0; i < ShapeCount; ++i)
    {
        Spectrum->Lpc[i] = Lpc[i];
        Spectrum->Reflection[i] = Reflection[i];
    }

    // cepstrum of the filter, each coefficient times its index.
    float Cepstrum[44];
    Cepstrum[0] = Gain;
    for (int n = 1; n < 44; ++n)
    {
        float Sum = n <= ShapeCount ? -(Lpc[n] * float(n)) : 0.0f;
        for (int k = 1; k <= ShapeCount && k < n; ++k)
            Sum = std::fmaf(-Lpc[k], Cepstrum[n - k], Sum);
        Cepstrum[n] = Sum;
    }
    for (int n = 1; n < 44; ++n)
        Cepstrum[n] *= CepstrumWeights[n];

    // the even and odd parts give amplitude and phase in one transform.
    float Re[EnvelopeBins] = {}, Im[EnvelopeBins] = {};
    Re[0] = Cepstrum[0];
    for (int n = 1; n < 44; ++n)
    {
        float* Target = n & 1 ? Im : Re;
        const int Mirror = n & 1 ? 63 - n / 2 : 64 - n / 2;
        Target[n / 2] = Cepstrum[n] * 1.69314718f;
        Target[Mirror] = Cepstrum[n] * 0.306852818f;
    }
    ForwardRealFft(Re, Im, 128);
    for (int i = 0; i < EnvelopeBins; ++i)
    {
        Envelope->LogAmplitude[i] = Re[i];
        Envelope->Phase[i] = Im[i];
    }
    float* Log = Envelope->LogAmplitude;
    SharpenEnvelope(Log, Gain, Reflection);

    if (Stretch == 1.0f && Shift == 0 && Start == 0) return;
    float Moved[EnvelopeBins];
    float OldSum = 0.0f, NewSum = 0.0f;
    for (int i = 0; i < EnvelopeBins; ++i)
    {
        Moved[i] = Log[i];
        if (i >= int16_t(Start))
        {
            const int Source = Truncate(float(i) * Stretch) + int16_t(Shift);
            Moved[i] = Log[Source > 64 ? 64 : Source];
        }
        OldSum = Log[i] + OldSum;
        NewSum += Moved[i];
    }
    const float Correction = (OldSum - NewSum) * 0.0153846154f;
    for (int i = 0; i < EnvelopeBins; ++i)
        Log[i] = Moved[i] + Correction;
}

// 8294db30
// envelope at the harmonics, between the last and the new one.
static void SampleEnvelope(float NoiseOffset, float Spacing, const FDecoderState* State, int Count, int VoicedCount, float Blend)
{
    float* Log = State->Envelope->LogAmplitude;
    float* Phase = State->Envelope->Phase;
    Log[64] = Log[63];
    Phase[64] = Phase[63];
    const auto Read = [](const float* Table, int Bin, float Part) { return std::fmaf(Table[Bin + 1] - Table[Bin], Part, Table[Bin]); };
    float Frequency = Spacing;
    for (int i = 0; i < Count; ++i)
    {
        // low frequencies are read a little higher than they are.
        const float Warped = Frequency > 97.0f ? std::fmaf(std::fmaf(-Frequency, 0.00160217285f, 1.40234375f), Frequency, 1.7890625f) : Frequency * 1.26953125f;
        const float Position = Warped * 0.25f;
        Frequency += Spacing;
        const int Bin = Truncate(Position);
        const float Part = Position - float(Bin);
        const float OldLog = Read(State->LastLogAmplitude, Bin, Part);
        const float OldPhase = Read(State->LastPhase, Bin, Part);
        State->HarmonicAmplitudes[i] = std::fmaf(Read(Log, Bin, Part) - OldLog, Blend, OldLog);
        State->HarmonicPhases[i] = std::fmaf(Read(Phase, Bin, Part) - OldPhase, Blend, OldPhase);
    }
    for (int i = VoicedCount; i < Count; ++i)
        State->HarmonicAmplitudes[i] += NoiseOffset;
}

// 8294bcc0
static void AdvancePhases(float Phase, int Count, float Pitch, float* Phases, float* Amplitudes)
{
    const int SpreadFrom = Truncate(Pitch * 0.1875f);
    float Total = Phase;
    float Spread = 0.318309873f;
    for (int i = 0; i < Count; ++i)
    {
        Phases[i] += Total;
        Total += Phase;
        if (i >= SpreadFrom) Spread += 0.0159154944f;
        if (!(i & 1)) Phases[i] += Spread;
    }
    for (int i = 0; i < (Count + 3) / 4 * 4; ++i)
        Amplitudes[i] = std::exp2(Amplitudes[i]);
}

// 82945da8
static void SynthesizeHarmonics(float Spacing, float OutputScale, float OutputPeak, int Count, int16_t* Samples, float* Overlap, const float* Phases, const float* Amplitudes)
{
    constexpr int Half = DecodedSamples / 2;
    float Re[SpectrumSize + 1] = {}, Im[SpectrumSize + 1] = {};
    float Frequency = Spacing;
    for (int i = 0; i < Count; ++i)
    {
        const float Amplitude = Amplitudes[i] * 0.5f;
        const int Bin = Truncate(Frequency + 0.5f);
        const int Angle = Truncate(std::fmaf(Phases[i], 40.7436638f, 0.5f)) & 0xff;
        Frequency += Spacing;
        Re[Bin] = CosineTable[Angle] * Amplitude;
        Im[Bin] = SineTable[Angle] * Amplitude;
    }
    InverseRealFft(Re, Im, 512);

    // fades from the last block's second part to this one's first.
    const float Step = 1.0f / float(DecodedSamples);
    float In = 0.0f, Out = 1.0f;
    for (int i = 0; i < DecodedSamples; ++i)
    {
        const float New = i & 1 ? Im[216 + i / 2] : Re[216 + i / 2];
        float Sample = std::fmaf(Overlap[i], Out, New * In);
        In += Step;
        Out -= Step;
        if (OutputPeak != 32767.0f) Sample = Sample * OutputScale * 3.05185094e-05f * OutputPeak;
        const int32_t Value = Sample == Sample ? Truncate(Sample) : 0;
        Samples[i] = int16_t(Value > 32767 ? 32767 : Value < -32768 ? -32768 : Value);
    }
    for (int i = 0; i < Half; ++i)
    {
        Overlap[i * 2] = Re[i];
        Overlap[i * 2 + 1] = Im[i];
    }
}

// 8294bd70
static void Synthesize(FDecoderState* State, float Pitch, float Voicing, float Blend, int16_t* Samples)
{
    const float Spacing = 512.0f / Pitch;
    int Count = Truncate(Pitch * 0.5f);
    if (Truncate(std::fmaf(float(Count), Spacing, 0.5f)) >= 256) --Count;
    if (Count > MaxHarmonics) Count = MaxHarmonics;

    // a mixed frame needs denser lines for its noise.
    const float VoicedBins = Voicing * 256.0f;
    const int Copies = VoicedBins < 256.0f ? MaxHarmonics / Count : 1;
    const int VoicedCount = Truncate(VoicedBins * Pitch * 0.001953125f);
    const int Total = Copies * Count;
    const int VoicedTotal = VoicedCount * Copies;
    const float LineSpacing = Spacing / float(Copies);

    int Range = 0;
    while (Range < 5 && !(Pitch > PitchLimits[Range]))
        ++Range;
    const float NoiseOffset = std::fmaf(ApproximateLog2(LineSpacing), 0.5f, PitchBias[Range]) - 5.0453186f;
    SampleEnvelope(NoiseOffset, Spacing, State, Count, VoicedCount, Blend);

    FHarmonicPhase* Phase = State->Phase;
    const float Advanced = std::fmaf(Phase->LastSpacing + Spacing, 0.490873873f, Phase->Phase);
    const int Turns = RoundAwayFromZero(Advanced * 0.159154937f);
    Phase->LastSpacing = Spacing;
    Phase->Phase = std::fmaf(-float(Turns), 6.28318548f, Advanced);
    float* Phases = State->HarmonicPhases;
    float* Amplitudes = State->HarmonicAmplitudes;
    AdvancePhases(Phase->Phase, Count, Pitch, Phases, Amplitudes);

    // spread from the end so that nothing is overwritten before it is read.
    int Line = Total - 1;
    for (int i = Count - 1; i >= 0; --i)
    {
        const float Amplitude = Amplitudes[i];
        const float LinePhase = Phases[i];
        for (int k = 0; k < Copies; ++k, --Line)
        {
            const bool bSilent = i < VoicedCount && k > 0;
            Amplitudes[Line] = bSilent ? 0.0f : Amplitude;
            Phases[Line] = bSilent ? 0.0f : LinePhase;
        }
    }
    for (int i = VoicedTotal; i < Total; ++i)
    {
        State->Seed = int32_t(uint64_t(uint32_t(State->Seed)) * 16807 % 0x7fffffff);
        Phases[i] = float(State->Seed) * 2.92583624e-09f;
    }

    float Sum = 0.0f;
    for (int i = 0; i < Total; ++i)
        Sum = Amplitudes[i] + Sum;
    const float Limit = Sum > 32767.0f ? 32767.0f / Sum : 1.0f;
    for (int i = 0; i < Total; ++i)
        Amplitudes[i] *= Limit;
    SynthesizeHarmonics(LineSpacing, State->OutputScale, State->OutputPeak, Total, Samples, State->Overlap, Phases, Amplitudes);
}

// 8294b6a0
static void SynthesizeHalf(FDecoderState* State, const FSpeechFrame* Frame, int16_t* Samples, int* SampleCount)
{
    if (State->bFrameDone == 1) Synthesize(State, Frame->MidPitch, Frame->MidVoicing, 0.5f, Samples);
    else Synthesize(State, Frame->Pitch, Frame->Voicing, 1.0f, Samples);
    *SampleCount += DecodedSamples;
}

// 829458f0
void DecodeHalfFrame(FDecoderState* State, int16_t* Samples, uint16_t* SampleCount, uint8_t* Bits, uint16_t Capacity, uint16_t* Byte, uint8_t* Bit, FDecodedSpectrum* Spectrum)
{
    const uint16_t FirstByte = *Byte;
    const uint8_t FirstBit = *Bit;
    FBitCursor Cursor = { Bits, Capacity, Byte, Bit };
    int32_t Parameters[ParameterCount];
    for (int i = 0; i < ParameterCount; ++i)
    {
        uint8_t Value;
        GetBits(Cursor, &Value, ParameterBits[i]);
        Parameters[i] = Value;
    }
    FSpeechFrame Frame;
    DequantizeFrame(State, Parameters, &Frame);
    *Spectrum = {};
    if (State->bFrameDone == 1)
        BuildEnvelope(Frame.Shape, State->Envelope, Frame.Gain, State->SpectrumStretch, State->SpectrumShift, State->SpectrumStart, Spectrum);
    int Written = 0;
    SynthesizeHalf(State, &Frame, Samples, &Written);
    *SampleCount = DecodedSamples;
    Spectrum->Gain = Frame.Gain;

    if (State->bFrameDone == 0)
    {
        State->bFrameDone = 1;
        State->LastPitch = Frame.Pitch;
        State->LastVoicing = Frame.Voicing;
    }
    else
    {
        // the second half reads the same bits again.
        State->bFrameDone = 0;
        *Byte = FirstByte;
        *Bit = FirstBit;
        const float Step = 1.0f / float(Written - 1);
        if (State->bFadeIn == 1)
        {
            State->bFadeIn = 0;
            for (int i = 0; i < Written; ++i)
                Samples[i] = int16_t(Truncate(float(Samples[i]) * float(i) * Step));
        }
    }
    Callbacks.Copy(State->LastLogAmplitude, State->Envelope->LogAmplitude, sizeof(State->Envelope->LogAmplitude));
    Callbacks.Copy(State->LastPhase, State->Envelope->Phase, sizeof(State->Envelope->Phase));
}

}
