#include "CodecTypes.h"

namespace VoiceCodec
{

constexpr int MaxPeaks = 100;

// 82948bb8, 8294c210
template <class T>
static int FreeBlock(T** Block)
{
    if (*Block) Callbacks.Free(*Block);
    *Block = nullptr;
    return 0;
}

// 829494c0
static int CreatePitchTracker(FPitchTracker** Tracker)
{
    *Tracker = static_cast<FPitchTracker*>(Callbacks.Allocate(1, sizeof(FPitchTracker)));
    if (!*Tracker) return 1;
    **Tracker = { 100.0f, 0.0f };
    return 0;
}

// 82949538
static int CreateRing(int Capacity, FSampleRing** Ring)
{
    FSampleRing* New = static_cast<FSampleRing*>(Callbacks.Allocate(1, sizeof(FSampleRing)));
    if (!New) return 1;
    *Ring = New;
    New->Capacity = Capacity;
    New->WritePosition = 0;
    return 0;
}

// 82948b08
static int16_t CreateOnsetFinder(FOnsetFinder** Finder)
{
    *Finder = static_cast<FOnsetFinder*>(Callbacks.Allocate(1, sizeof(FOnsetFinder)));
    if (!*Finder) return 1;
    **Finder = {};
    return 0;
}

// 82948c08
static int CreateHistory(FUnusedHistory** Out)
{
    if (!Out) return 1;
    *Out = nullptr;
    FUnusedHistory* History = static_cast<FUnusedHistory*>(Callbacks.Allocate(1, sizeof(FUnusedHistory)));
    if (!History) return 1;
    *Out = History;
    History->History = static_cast<float*>(Callbacks.Allocate(13, sizeof(float)));
    if (!History->History) return 1;
    Callbacks.Set(History->History, 0, 13 * sizeof(float));
    History->Value = 1000.0f;
    History->Sum = 0.0f;
    return 0;
}

// 82948cb0
static int FreeHistory(FUnusedHistory** History)
{
    if (!*History) return 0;
    FreeBlock(&(*History)->History);
    Callbacks.Free(*History);
    return 0;
}

// 82944e18
int16_t CreateEncoderState(FEncoderState** Out, int Rate)
{
    if (!Out) return 1;
    *Out = nullptr;
    FEncoderState* State = static_cast<FEncoderState*>(Callbacks.Allocate(1, sizeof(FEncoderState)));
    if (!State) return 1;
    *Out = State;
    State->Rate = Rate;
    State->bUseMask = 1;
    State->Mask = static_cast<FVoiceMask*>(Callbacks.Allocate(1, sizeof(FVoiceMask)));
    if (!State->Mask) return 1;
    *State->Mask = { 1.0f, 1.0f, 1.0f, 0.0f, 0, 1.0f, 0 };
    if (CreateRing(FSampleRing::Size, &State->Ring) != 0) return 1;
    State->LastRawVoicing = 0.0f;
    if (CreatePitchTracker(&State->PitchTracker) != 0) return 1;
    if (CreateHistory(&State->History) != 0) return 1;
    if (CreateOnsetFinder(&State->OnsetFinder) != 0) return 1;
    State->LastCorrelation = 0.0f;
    State->LastVoicing = 0.0f;
    State->bEnabled = 1;
    State->SentVoicing = 0.0f;
    State->Mode = 1;
    State->LevelControl = nullptr;
    State->LastPitch = 100.0f;
    State->SentPitch = 100.0f;
    return 0;
}

// 82944f48
int FreeEncoderState(FEncoderState** Handle)
{
    FEncoderState* State = *Handle;
    if (!State) return 0;
    FreeBlock(&State->Ring);
    FreeBlock(&State->PitchTracker);
    FreeHistory(&State->History);
    FreeBlock(&State->OnsetFinder);
    FreeBlock(&State->Mask);
    Callbacks.Free(State);
    return 0;
}

// 82949e28
int GetWindowLength(float Pitch)
{
    if (Pitch > 96.0f) return 261;
    if (Pitch > 88.0f) return 241;
    if (Pitch > 80.0f) return 221;
    if (Pitch > 72.0f) return 201;
    if (Pitch > 64.0f) return 181;
    return 161;
}

// 82948900
// moves the analysis window toward the place where the smoothed energy changes most.
static int FindOnset(FOnsetFinder* Finder, const FSampleRing* Ring, int Offset, int WindowLength, float* Samples)
{
    int Index = Finder->Index;
    float Energy = Finder->Energy[Index], Product = Finder->Product[Index];
    float EnergySum = Finder->EnergySum, ProductSum = Finder->ProductSum;
    float BestEnergy = 1.0f, BestChange = 0.159999996f;
    int Best = 0;
    const int First = Finder->Position - 150;
    ReadRing(Ring, Offset, 161, Samples);
    for (int i = 0; i < 160; i += 2)
    {
        const float Scaled = Samples[i] * 0.0310058594f;
        Energy = std::fmaf(Samples[i], Scaled, Energy * 0.968994141f);
        Product = std::fmaf(Samples[i + 1], Scaled, Product * 0.968994141f);
        Index = (Index + 1) % 4;
        const float OldEnergy = Finder->Energy[Index], OldProduct = Finder->Product[Index];
        Finder->Energy[Index] = Energy;
        Finder->Product[Index] = Product;
        const float Change = std::fabs(std::fmaf(EnergySum, Product, -(ProductSum * Energy)));
        const float Weight = EnergySum * Energy;
        EnergySum = EnergySum + Energy - OldEnergy;
        ProductSum = ProductSum + Product - OldProduct;
        // compared as integers, which turns the order around when both are negative.
        if (i >= First && FloatBits(Change * BestEnergy) > FloatBits(Weight * BestChange))
        {
            BestEnergy = Weight;
            BestChange = Change;
            Best = i;
        }
    }
    Finder->EnergySum = EnergySum;
    Finder->ProductSum = ProductSum;
    Finder->Position = Best;
    Finder->Index = Index;

    const int Reach = Offset - (WindowLength >> 1);
    if (Best > 80)
    {
        const int Shift = Truncate(std::fmaf(float(Reach) * float(160 - Best), 0.0125000002f, 0.5f));
        return Shift > 40 ? 40 : Shift;
    }
    const int Shift = -Truncate(std::fmaf(float(Reach * Best), 0.0125000002f, 0.5f));
    return Shift < -40 ? -40 : Shift;
}

// 8294ae10
static void FindSpectrumPeaks(const float* Re, const float* Im, float* Power, float* Amplitudes, float* Frequencies, int* Count, int MaxCount)
{
    int Peaks[MaxPeaks];
    PowerSpectrum(Re, Im, SpectrumSize, Power);
    FindPeaks(Power, 0, SpectrumSize, MaxCount, Peaks, Count);
    for (int i = 0; i < *Count; ++i)
    {
        const int Bin = Peaks[i];
        Frequencies[i] = float(Bin) + FitParabola(Power[Bin - 1], Power[Bin], Power[Bin + 1], &Amplitudes[i]);
    }
    if (*Count > 3) return;
    *Count = 36;
    float Frequency = 7.0f;
    for (int i = 0; i < 36; ++i, Frequency += 7.0f)
    {
        Frequencies[i] = Frequency;
        Amplitudes[i] = Power[(i + 1) * 7];
    }
}

// 8294a9f0
// the highest peak of each harmonic, or the spectrum itself where there is none.
static int PickHarmonics(const float* Spectrum, const float* Amplitudes, const float* Frequencies, int Count, float Spacing, float* OutAmplitudes, float* OutFrequencies, int MaxCount)
{
    const float Half = Spacing * 0.5f;
    const float End = 256.0f - Half;
    float Low = Half, High = Half + Spacing;
    int Found = 0, Peak = 0;
    while (Peak < Count && Frequencies[Peak] < Half)
        ++Peak;
    if (!(Half < End)) return 0;
    do
    {
        if (Found >= MaxCount) break;
        float Highest = 0.0f;
        for (int i = Peak; i < Count && Frequencies[i] < High; ++i)
        {
            if (!(Highest < Amplitudes[i])) continue;
            Highest = Amplitudes[i];
            Peak = i;
        }
        float Frequency;
        if (Highest > 0.0f)
        {
            Frequency = Frequencies[Peak];
        }
        else
        {
            const int Bin = Truncate(std::fmaf(High + Low, 0.5f, 0.5f));
            Highest = Spectrum[Bin] + 9.99999997e-07f;
            Frequency = float(Bin);
        }
        OutAmplitudes[Found] = Highest;
        OutFrequencies[Found++] = Frequency;
        Low = Half + Frequency;
        High = Low + Spacing;
        if (High > 256.0f) High = 256.0f;
        while (Peak < Count && Frequencies[Peak] < Low)
            ++Peak;
    } while (Low < End);
    return Found;
}

// 8294ab80
// steps that hold the amplitude of the nearest harmonic.
static void BuildStepEnvelope(const float* Spectrum, const float* Amplitudes, const float* Frequencies, int Count, float* Envelope, float Spacing, int MaxCount)
{
    float Harmonics[MaxPeaks] = {}, Positions[MaxPeaks];
    const int HarmonicCount = PickHarmonics(Spectrum, Amplitudes, Frequencies, Count, Spacing, Harmonics, Positions, MaxCount);
    float Value = std::exp2(std::log2(Harmonics[0]) - 0.0500000007f);
    float Last = 0.0f;
    int Bin = 0, End = 0;
    for (int i = 0; i < HarmonicCount; ++i)
    {
        End = Truncate((Positions[i] + Last) * 0.5f + 0.5f);
        while (Bin < End)
            Envelope[Bin++] = Value;
        Last = Positions[i];
        Value = Harmonics[i];
    }
    End += Truncate(Spacing);
    if (End > SpectrumSize) End = SpectrumSize;
    while (Bin < End)
        Envelope[Bin++] = Value;
    for (int i = End; i < SpectrumSize; ++i)
        Envelope[i] = Envelope[i - 1] * 0.999000013f;
}

// 829450c0
// log2 of the envelope, straight lines between the harmonics.
static void InterpolateLog(float Spacing, float* Envelope, int Count)
{
    float Values[81], Positions[81];
    int Bins[81];
    int Lines = Truncate(float(Count - 1) / Spacing) + 1;
    if (Lines > 80) Lines = 80;
    float Position = 0.0f;
    for (int i = 0; i < Lines; ++i, Position += Spacing)
    {
        Bins[i] = Truncate(Position + 0.5f);
        Values[i] = ApproximateLog2(Envelope[Bins[i]]);
        Positions[i] = Position;
    }
    Values[Lines] = ApproximateLog2(Envelope[Count - 1]);
    Bins[Lines] = Count;
    Positions[Lines] = float(Count - 1);
    for (int i = 0; i < Lines; ++i)
    {
        const float Inverse = 1.0f / (Positions[i + 1] - Positions[i]);
        for (int Bin = Bins[i]; Bin < Bins[i + 1]; ++Bin)
            Envelope[Bin] = std::fmaf((float(Bin) - Positions[i]) * (Values[i + 1] - Values[i]), Inverse, Values[i]);
    }
}

// 8294d288
// frequency warp in place, the target runs down from the last bin.
static void WarpSpectrum(const float* Source, float* Dest)
{
    uint32_t Slope = 0xa280;
    int Target = 255;
    for (; Target > 86; --Target)
    {
        Slope -= 0xa2;
        Dest[Target] = Source[((((Slope >> 8) + 0x41) * uint32_t(Target) + 0xd1) >> 8) + 0x1d];
    }
    uint32_t Position = 0x457d;
    for (; Target >= 0; --Target)
    {
        Position -= 0xcb;
        Dest[Target] = Source[Position >> 8];
    }
}

// 8294a660
static void ComputeGainAndFilter(float* LogSpectrum, int Order, float* Gain, float* Lpc, float* Reflection)
{
    WarpSpectrum(LogSpectrum, LogSpectrum);
    // the original leaves the last bin unset. an index of the peak search lies there, as a float next to nothing.
    float Re[65], Im[65] = {};
    for (int i = 0; i < 64; ++i)
        Re[i] = std::exp2(LogSpectrum[i * 4]);
    Re[64] = 0.0f;
    InverseRealFft(Re, Im, 128);
    float Correlation[ShapeCount + 1];
    Correlation[0] = Re[0] * 0.0078125f;
    for (int i = 1; i <= Order; ++i)
        Correlation[i] = (i & 1 ? Im[i / 2] : Re[i / 2]) * 0.00781249208f;
    float Error;
    SolveLevinson(Correlation, Order, Lpc, Reflection, &Error);
    *Gain = ApproximateLog2(Error) * 0.5f;
}

// 8294a868
static void ReflectionToAngles(int Count, const float* Reflection, float* Angles)
{
    for (int i = 0; i < Count; ++i)
        Angles[i] = float(std::asin(double(Reflection[i])));
}

// 82945280
static void AnalyzeSpectrum(const FSampleRing* Ring, const float* Re, const float* Im, FSpeechFrame* Frame, FEncoderState* State, int WindowLength, int Offset, float* Correlation)
{
    float Envelope[SpectrumSize + 1], Amplitudes[MaxPeaks], Frequencies[MaxPeaks], Work[320];
    int Count;
    FindSpectrumPeaks(Re, Im, Envelope, Amplitudes, Frequencies, &Count, MaxPeaks);
    const float Spacing = 512.0f / Frame->Pitch;
    BuildStepEnvelope(Envelope, Amplitudes, Frequencies, Count, Envelope, Spacing, MaxPeaks);
    MeasureVoicing(&State->LastRawVoicing, Envelope, &Frame->Pitch, &Frame->Voicing, Amplitudes, Frequencies, Count, MaxPeaks);
    InterpolateLog(Spacing, Envelope, SpectrumSize);

    const FVoiceMask& Mask = *State->Mask;
    if (Mask.SpectrumStretch != 1.0f || Mask.SpectrumShift != 0)
    {
        float OldSum = 0.0f, NewSum = 0.0f;
        for (int i = 0; i < SpectrumSize; ++i)
        {
            const int16_t Source = int16_t(Truncate(float(i) * Mask.SpectrumStretch) + Mask.SpectrumShift);
            Work[i] = i < Mask.SpectrumStart || Source < 0 ? Envelope[i] : Envelope[Source > 255 ? 255 : Source];
            NewSum += Work[i];
            OldSum = Envelope[i] + OldSum;
        }
        for (int i = 0; i < SpectrumSize; ++i)
            Work[i] += (OldSum - NewSum) * 0.00390625f;
        // the original copies 256 bytes, not 256 values.
        Callbacks.Copy(Envelope, Work, 256);
    }
    ComputeGainAndFilter(Envelope, ShapeCount, &Frame->Gain, Amplitudes, Frequencies);
    ReflectionToAngles(ShapeCount, Frequencies, Frame->Shape);

    ReadRing(Ring, Offset + 145, WindowLength, Work);
    Scale(Work, WindowLength, 2.0f, Work);
    ApplyHammingWindow(Work, WindowLength);
    RefinePitch(Work, WindowLength, Frame->Pitch, Correlation, 0.0f);
    Frame->Voicing = SmoothVoicing(*Correlation, Frame->Voicing, State->LastVoicing, Frame->Pitch, State->LastPitch);
}

// 8294b290
static void AnalyzeMiddle(FEncoderState* State, FSpeechFrame* Frame, int Offset, float Correlation, bool bDoublePitch)
{
    float Pitch = FindMiddlePitch(State->LastPitch, Frame->Pitch, State->LastVoicing, Frame->Voicing);
    if (bDoublePitch) Pitch *= 2.0f;
    const int Length = GetWindowLength(Pitch);
    float Samples[264], MiddleCorrelation;
    ReadRing(State->Ring, Offset, Length, Samples);
    ApplyHammingWindow(Samples, Length);
    Frame->MidPitch = RefinePitch(Samples, Length, Pitch, &MiddleCorrelation, 0.100000001f);
    if (bDoublePitch) Frame->MidPitch *= 0.5f;

    const float Voicing = Frame->Voicing, LastVoicing = State->LastVoicing;
    if (State->LastCorrelation < 0.100000001f) State->LastCorrelation = 0.100000001f;
    if (Correlation < 0.100000001f) Correlation = 0.100000001f;
    float Middle;
    if (std::fabs(Voicing - LastVoicing) < 0.150000006f)
    {
        Middle = (LastVoicing + Voicing) * 0.5f;
    }
    else
    {
        // a weak middle follows the less voiced end, a strong one the other.
        const bool bUseNew = (Voicing > LastVoicing) != (MiddleCorrelation < 0.349999994f);
        Middle = (bUseNew ? Voicing / Correlation : LastVoicing / State->LastCorrelation) * MiddleCorrelation;
    }
    if (Middle < 0.0f) Middle = 0.0f;
    if (Middle > 1.0f) Middle = 1.0f;
    State->LastCorrelation = Correlation;
    Frame->MidVoicing = Middle;
}

// 829454f8
int AnalyzeFrame(const int16_t* Input, FEncoderState* State, FSpeechFrame* Frame)
{
    if (!(State->bEnabled & State->Mode)) return 1;
    float Samples[320];
    for (int i = 0; i < FrameSamples; ++i)
        Samples[i] = float(Input[i]);
    WriteRing(State->Ring, 0, FrameSamples, Samples);
    Frame->Pitch = AnalyzePitch(State->Ring, State->PitchTracker, &State->Energy);
    const int Length = GetWindowLength(Frame->Pitch);
    const int Offset = FindOnset(State->OnsetFinder, State->Ring, 145, Length, Samples);
    ReadRing(State->Ring, Offset + 145, Length, Samples);
    Scale(Samples, Length, 2.0f, Samples);
    ApplyHammingWindow(Samples, Length);
    float Re[SpectrumSize + 1], Im[SpectrumSize + 1], Correlation;
    TransformCentered(Samples, Length, 9, Re, Im);
    AnalyzeSpectrum(State->Ring, Re, Im, Frame, State, Length, Offset, &Correlation);
    AnalyzeMiddle(State, Frame, 225, Correlation, false);
    State->LastMode = State->Mode;
    State->LastPitch = Frame->Pitch;
    State->LastVoicing = Frame->Voicing;
    if (State->LevelControl) UpdateLevelControl(State->LevelControl, State->Energy, Frame->Voicing);
    if (State->bUseMask)
    {
        const FVoiceMask& Mask = *State->Mask;
        float Frequency = std::fmaf(SampleRate / Frame->Pitch * Mask.PitchFactor, Mask.PitchScale, Mask.PitchOffset);
        if (Frequency < 50.0f) Frequency = 50.0f;
        if (Frequency > 1000.0f) Frequency = 1000.0f;
        Frame->Voicing = Mask.VoicingScale * Frame->Voicing;
        Frame->Pitch = SampleRate / Frequency;
    }
    return 0;
}

}
