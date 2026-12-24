#include "CodecTypes.h"

// pitch in the spectrum: a comb score over fixed lags picks candidates, the shape of their harmonics decides.

namespace VoiceCodec
{

namespace
{

constexpr int PitchBins = 92;
constexpr int EndOfPeaks = 0x7fff;

struct FBestPeriod
{
    float Period;
    float Score;
};

}

// 829494a8
void GetLags(const float** Table, int* Count)
{
    *Table = Lags;
    *Count = LagCount;
}

// 82948d20
// the bin above which only a twentieth of the energy is left.
int FindSpectrumEnd(const float* Power, int Count)
{
    float Total = 0.0f;
    for (int i = Count - 1; i >= 0; --i)
        Total = Power[i] + Total;
    const float Limit = Total * 0.0500000007f;
    float Sum = 0.0f;
    int Bin = Count - 1;
    for (; Bin >= 0; --Bin)
    {
        Sum = Power[Bin] + Sum;
        if (!(Sum < Limit)) break;
    }
    return Bin + 2 < 76 ? 76 : Bin + 2;
}

// 82948da8
// power of the inverse filter at Count points.
static void EvaluateFilter(const float* Lpc, int Order, float* Power, int Count)
{
    float Re[68], Im[68];
    const int Coefficients = Order + 1;
    int Filled = 0;
    for (; Filled < Coefficients / 2; ++Filled)
    {
        Re[Filled] = Lpc[Filled * 2];
        Im[Filled] = Lpc[Filled * 2 + 1];
    }
    if (Filled * 2 != Coefficients)
    {
        Re[Filled] = Lpc[Filled * 2];
        Im[Filled] = 0.0f;
        ++Filled;
    }
    Callbacks.Set(Re + Filled, 0, (65 - Filled) * sizeof(float));
    Callbacks.Set(Im + Filled, 0, (65 - Filled) * sizeof(float));
    ForwardRealFft(Re, Im, 128);

    const int Step = RoundAwayFromZero(64.0f / float(Count) * 32768.0f);
    int Position = 0x4000;
    for (int i = 0; i < Count - 1; ++i, Position += Step)
    {
        const int Bin = Position >> 15;
        Power[i] = std::fmaf(Im[Bin], Im[Bin], Re[Bin] * Re[Bin]);
    }
    const int Last = Count - 1 > 0 ? Count - 1 : 0;
    const int Bin = (Step * Last + 0x4000) >> 15;
    Power[Last] = Bin < 64 ? std::fmaf(Im[Bin], Im[Bin], Re[Bin] * Re[Bin]) : Power[Last - 1];
}

// 82948f80
// autocorrelation of a signal that has this power spectrum.
static void CorrelateFromPower(const float* Power, int Count, float* Correlation, int Order)
{
    float Re[68], Im[68];
    const int Step = RoundAwayFromZero(float(Count) * 0.015625f * 32768.0f);
    Re[0] = 0.0f;
    int Position = Step + 0x4000;
    for (int i = 1; i < 64; ++i, Position += Step)
        Re[i] = Power[Position >> 15];
    Re[64] = 0.0f;
    Callbacks.Set(Im, 0, 65 * sizeof(float));
    InverseRealFft(Re, Im, 128);

    const int Values = Order + 1;
    for (int i = 0; i < Values / 2; ++i)
    {
        Correlation[i * 2] = Re[i] * 0.0078125f;
        Correlation[i * 2 + 1] = Im[i] * 0.0078125f;
    }
    if (Values & 1) Correlation[Values - 1] = Re[Values / 2] * 0.0078125f;
}

// 829490e0
// keeps the peaks that stand out of the spectrum's envelope.
static void SelectPeaks(const float* Power, int Count, int* Peaks, int* PeakCount, float Maximum)
{
    FindPeaks(Power, 0, 87, 43, Peaks, PeakCount);

    int Order = Truncate(std::ceil(double(float(Count) * 0.0581395365f)));
    if (Order > 7) Order = 7;
    float Correlation[8], Lpc[12], Reflection[8], Filter[PitchBins + 4], Error;
    CorrelateFromPower(Power, Count, Correlation, Order);
    Correlation[0] *= 1.00000095f;
    SolveLevinson(Correlation, Order, Lpc, Reflection, &Error);
    ExpandBandwidth(Lpc, Lpc, Order, 0.980000019f);
    EvaluateFilter(Lpc, Order, Filter, Count);

    const float FlatLimit = Error * 0.200000003f;
    const float PowerLimit = Maximum * 0.000655359996f;
    int Kept = 0;
    for (int i = 0; i < *PeakCount; ++i)
    {
        const int Bin = Peaks[i];
        if (Bin < Count && !(Filter[Bin] * Power[Bin] < FlatLimit) && Power[Bin] > PowerLimit) Peaks[Kept++] = Bin;
    }
    for (int i = 0; i < 4; ++i)
        Peaks[Kept + i] = EndOfPeaks;
    *PeakCount = Kept;
}

// 8294dc98
// a peak between two multiples counts as much as it is close to one.
static float ScoreLag(float Lag, const int* Peaks, const float* Power, int Count, float Factor)
{
    const int Phase = Truncate(Lag * 64.0f); // of one bin, 1 << 15 is a period
    const int Spacing = 0x10000000 / Truncate(Lag * 128.0f); // of the harmonics in 1/4096 bin
    while (*Peaks * Phase < 0x4000)
        ++Peaks;

    float Cross = 1.00000002e-16f;
    float Energy = 1.00000002e-16f;
    int Limit = 0x4000;
    for (int Position = Spacing + 0x800; (Position >> 12) < Count; Position += Spacing)
    {
        float Best = 1.00000002e-16f;
        Limit += 0x8000;
        for (; *Peaks * Phase < Limit; ++Peaks)
        {
            const float Value = (CosineTable[*Peaks * Phase >> 7 & 0xff] + 1.0f) * Power[*Peaks];
            if (Value > Best) Best = Value;
        }
        const float Harmonic = Power[Position >> 12];
        Cross = std::fmaf(Harmonic, Best, Cross);
        Energy = std::fmaf(Harmonic, Harmonic, Energy);
    }
    return std::fmaf(Cross, 0.5f, -(Energy * 0.375f)) * Factor;
}

// 8294c498
// goes from the longest lag to shorter ones, up to five local maxima.
static int PickLags(const float* Scores, int* Picked, int* Strongest)
{
    float Level = -1.0f;
    int Count = 0;
    int Best = 0;
    int Last = LagCount - 1;
    do
    {
        int Index;
        float Score;
        FindMaximum(Scores, Last + 1, &Index, &Score);
        if (Score < Level * 0.779999971f) break;
        Picked[Count] = Index;
        if (!(Score < Level * 0.839999974f)) Best = Count;
        Level = Score;
        ++Count;

        const float NextLag = Lags[Index] * 0.833333313f;
        if (NextLag < Lags[0]) break;
        Last = Index;
        while (Lags[Last] > NextLag)
            --Last;
        while (Last >= 0 && Scores[Last] < Scores[Last + 1])
            --Last;
        if (Last < 0) break;
    } while (Count < 5);
    *Strongest = Best;
    return Count;
}

// 8294c5c0
// a very short lag whose multiples score badly is dropped or replaced.
static void CheckShortestLag(const float* Scores, int* Picked, int* PickedCount, int* StrongestPicked)
{
    int Count = *PickedCount;
    int Strongest = *StrongestPicked;
    int Index = Picked[Count - 1];
    const float Lag = Lags[Index];
    if (Lag > 30.0f) return;

    const float Limit = Scores[Index] * 0.200000003f;
    bool bAlone = false;
    do ++Index; while (Lags[Index] < Lag * 2.0f);
    if (Scores[Index - 1] < Limit && Scores[Index] < Limit) bAlone = true;
    do ++Index; while (Lags[Index] < Lag * 3.0f);
    if (Scores[Index - 1] < Limit && Scores[Index] < Limit) bAlone = true;
    if (!bAlone) return;

    if (Count == 1)
    {
        int Offset;
        float Score;
        FindMaximum(Scores + Index, LagCount - Index, &Offset, &Score);
        Picked[0] = Offset + Index;
        return;
    }
    --Count;
    if (Strongest == Count) Strongest = 0;
    *StrongestPicked = Strongest;
    *PickedCount = Count;
}

// 8294c700
static int FindCandidates(const float* Power, int Count, const int* Peaks, float* Pitches, float* CandidateScores, const FPitchTracker& Last, int* StrongestCandidate)
{
    const float Factor = 10.0f / (DotProduct(Power, Power, Count) + 9.99999997e-07f);
    float Scores[LagCount];
    for (int i = 0; i < LagCount; i += 2)
        Scores[i] = ScoreLag(Lags[i], Peaks, Power, Count, Factor);
    for (int i = 0; i < LagCount; i += 2)
        Scores[i + 1] = Scores[i];

    // the lag near the last pitch is a candidate as well.
    int Near = 0;
    while (Lags[Near] < Last.Pitch * 0.75f)
        ++Near;
    float NearScore = Scores[Near];
    for (int i = Near; i < LagCount && !(i > Near && Lags[i] > Last.Pitch * 1.33299994f); ++i)
    {
        if (NearScore < Scores[i])
        {
            NearScore = Scores[i];
            Near = i;
        }
    }
    const float OriginalScore = Scores[Near];
    if (Last.Score > NearScore) NearScore = (NearScore + Last.Score) * 0.5f;
    Scores[Near] = NearScore;

    int Picked[8];
    int Strongest;
    int PickedCount = PickLags(Scores, Picked, &Strongest);
    CheckShortestLag(Scores, Picked, &PickedCount, &Strongest);

    bool bPicked = false;
    int Slot = 0;
    for (; Slot < PickedCount; ++Slot)
    {
        if (Picked[Slot] == Near) bPicked = true;
        if (Near > Picked[Slot]) break;
    }
    if (!bPicked)
    {
        const float Limit = Scores[Picked[Strongest]] * 0.839999974f;
        const bool bGoodLast = Slot == PickedCount && !(Scores[Near] < Scores[Picked[0]] * 0.720000029f);
        if (bGoodLast || (Slot > Strongest && !(Scores[Near] < Limit)))
        {
            for (int i = PickedCount; i > Slot; --i)
                Picked[i] = Picked[i - 1];
            Picked[Slot] = Near;
            if (!(Scores[Near] < Limit)) Strongest = Slot;
            ++PickedCount;
        }
    }
    Scores[Near] = OriginalScore;

    int Found = 0;
    for (int i = 0; i < PickedCount; ++i)
    {
        if (i != 0 && i != PickedCount - 1 && i != Strongest) continue;
        if (i == Strongest) *StrongestCandidate = Found;
        const int Index = Picked[i];
        float Score = Scores[Index];
        float Pitch = Lags[Index];
        float Between[2];
        int BetweenCount = 0;
        if (Index > 0) Between[BetweenCount++] = (Lags[Index - 1] + Lags[Index]) * 0.5f;
        if (Index + 1 < LagCount) Between[BetweenCount++] = (Lags[Index + 1] + Lags[Index]) * 0.5f;
        for (int k = 0; k < BetweenCount; ++k)
        {
            const float BetweenScore = ScoreLag(Between[k], Peaks, Power, Count, Factor);
            if (BetweenScore > Score)
            {
                Pitch = Between[k];
                Score = BetweenScore;
            }
        }
        Pitches[Found] = Pitch;
        if (Index == Near && Last.Score > Score) Score = (Score + Last.Score) * 0.5f;
        CandidateScores[Found] = Score;
        ++Found;
    }
    return Found;
}

// 8294c260
// how well the bins around each harmonic look like the window's main lobe, 1 is perfect.
static float MatchHarmonics(float Pitch, const float* Re, const float* Im, int BinCount)
{
    const float Spacing = 512.0f / Pitch;
    const int Step = Truncate(std::fmaf(Spacing, 32768.0f, 0.5f));
    const int HalfStep = Step >> 1;
    const int HarmonicCount = Truncate(float(BinCount) / Spacing);
    float Sum = 0.0f;
    int Center = 0x4000;
    int End = (HalfStep + 0x4000) >> 15;
    for (int Harmonic = 0; Harmonic < HarmonicCount; ++Harmonic)
    {
        Center += Step;
        int Bin = End;
        End = (Center + HalfStep) >> 15;
        const float PeakRe = Re[Center >> 15];
        const float PeakIm = Im[Center >> 15];
        float Total = 1.00000002e-16f;

        int Offset = Bin * 32 - ((Center - 0x3e00) >> 10); // in 1/32 bin
        if (Offset <= -112)
        {
            const int Skipped = int(uint32_t(-112 - Offset) >> 5) + 1;
            Offset += Skipped * 32;
            for (int i = 0; i < Skipped; ++i, ++Bin)
                Total += std::fmaf(Im[Bin], Im[Bin], Re[Bin] * Re[Bin]);
        }
        float Error = Total;
        for (; Offset < 112 && Bin < End; Offset += 32, ++Bin)
        {
            const float Lobe = HarmonicLobe[Offset + 112];
            const float ErrorRe = std::fmaf(-Lobe, PeakRe, Re[Bin]);
            const float ErrorIm = std::fmaf(-Lobe, PeakIm, Im[Bin]);
            Total += std::fmaf(Im[Bin], Im[Bin], Re[Bin] * Re[Bin]);
            Error += std::fmaf(ErrorIm, ErrorIm, ErrorRe * ErrorRe);
        }
        for (; Bin < End; ++Bin)
        {
            const float Power = std::fmaf(Im[Bin], Im[Bin], Re[Bin] * Re[Bin]);
            Total += Power;
            Error += Power;
        }
        Sum += Error / Total;
    }
    return 1.0f - Sum / float(HarmonicCount);
}

// 8294c450
static int GetMatchedBins(int BinCount, float Pitch)
{
    const int Bins = Truncate(std::fmaf(512.0f / Pitch, 3.9000001f, 0.5f));
    return Bins < BinCount ? Bins : BinCount;
}

// 82949290
float SearchPitch(const float* Re, const float* Im, FPitchTracker* Tracker)
{
    float Power[PitchBins];
    PowerSpectrum(Re, Im, PitchBins, Power);
    int MaximumBin;
    float Maximum;
    FindMaximum(Power, PitchBins, &MaximumBin, &Maximum);
    const int BinCount = FindSpectrumEnd(Power, 86);
    int Peaks[48];
    int PeakCount;
    SelectPeaks(Power, BinCount, Peaks, &PeakCount, Maximum);

    if (Maximum > 0.0f) Maximum = 1.0f / Maximum;
    for (int i = BinCount - 1; i >= 0; --i)
        Power[i] = std::sqrt(std::sqrt(std::sqrt(Maximum * Power[i])));

    float Pitches[4], Scores[4], Matches[4];
    int Strongest;
    const int CandidateCount = FindCandidates(Power, BinCount, Peaks, Pitches, Scores, *Tracker, &Strongest);
    const int Last = CandidateCount - 1;
    const int MatchedBins = GetMatchedBins(BinCount, Pitches[Last]);
    for (int i = Last; i >= 0; --i)
        Matches[i] = MatchHarmonics(Pitches[i], Re, Im, MatchedBins);

    // the longest period wins unless a shorter one fits clearly better.
    int Best = 0;
    if (Strongest < Last)
    {
        if (Strongest == 0 || !(Matches[Strongest] < Matches[0] * 0.75f))
            Best = Matches[Last] < Matches[Strongest] * 1.10000002f ? Strongest : Last;
    }
    else if (!(Matches[Last] < Matches[0] * 0.879999995f))
    {
        Best = Last;
    }
    Tracker->Score = Scores[Best];
    Tracker->Pitch = Pitches[Best];
    return Pitches[Best];
}

// 82944fd8
float AnalyzePitch(const FSampleRing* Ring, FPitchTracker* Tracker, float* Energy)
{
    constexpr int Length = 291;
    constexpr int Half = Length / 2;
    float Samples[Length];
    ReadRing(Ring, Half, Length, Samples);
    for (int i = 0; i < Half; ++i)
    {
        Samples[i] *= AnalysisWindow[i];
        Samples[Length - 1 - i] *= AnalysisWindow[i];
    }
    Samples[Half] *= AnalysisWindow[Half];
    *Energy = DotProduct(Samples, Samples, Length) * 0.00343642617f;

    float Re[SpectrumSize + 1], Im[SpectrumSize + 1];
    TransformCentered(Samples, Length, 9, Re, Im);
    return SearchPitch(Re, Im, Tracker);
}

// 8294a3d8
float FindMiddlePitch(float LastPitch, float Pitch, float LastVoicing, float Voicing)
{
    if (!(Pitch > LastPitch * 1.25f) && !(Pitch < LastPitch * 0.800000012f)) return (LastPitch + Pitch) * 0.5f;

    // a jump: the better voiced end counts.
    const bool bUseLast = LastVoicing > Voicing;
    const float Chosen = bUseLast ? LastPitch : Pitch;
    const float ChosenVoicing = bUseLast ? LastVoicing : Voicing;
    if (Chosen < 30.0f && ChosenVoicing * Chosen * 0.5f < 1.0f) return Pitch > LastPitch ? Pitch : LastPitch;
    return Chosen;
}

// 8294a480
// normalized autocorrelation around a period.
float RefinePitch(const float* Samples, int Count, float Pitch, float* Correlation, float Range)
{
    int Width = Truncate(std::fmaf(Pitch, Range, 0.5f));
    if (Width > 4) Width = 4;
    int First = Truncate(Pitch - float(Width) + 0.5f);
    int Last = Truncate(float(Width) + Pitch + 0.5f);
    if (First < 8) First = 8;
    if (Last > 160) Last = 160;

    float Best = -3.40282347e+38f, Before = 0.0f, After = 0.0f, Previous = 0.0f;
    int BestLag = First;
    int Lag = First;
    do
    {
        const float Value = DotProduct(Samples, Samples + Lag, Count - Lag);
        if (Value > Best)
        {
            Best = Value;
            BestLag = Lag;
            Before = Previous;
        }
        else if (BestLag == Lag - 1)
        {
            After = Value;
        }
        Previous = Value;
        ++Lag;
    } while (Lag <= Last);

    float Result = float(BestLag);
    if (BestLag > First && BestLag < Last)
        Result += FitParabola(Before, Best, After, Correlation);
    else
        *Correlation = Best;

    const int Overlap = Count - BestLag;
    const float FirstEnergy = DotProduct(Samples, Samples, Overlap);
    const float SecondEnergy = DotProduct(Samples + BestLag, Samples + BestLag, Overlap);
    *Correlation /= std::sqrt(std::fmaf(SecondEnergy, FirstEnergy, 9.99999997e-07f));
    return Result;
}

// 8294af98
// adds the distances of neighbouring peaks to the peaks, their products are the weights.
static void CombinePeaks(const float* Amplitudes, const float* Frequencies, int Count, float* Weights, float* Positions, int* OutCount, int MaxCount)
{
    int Total = Count < MaxCount ? Count : MaxCount;
    for (int i = 0; i < Total; ++i)
    {
        Weights[i] = Amplitudes[i];
        Positions[i] = Frequencies[i];
    }
    for (int Distance = 1; Distance <= 2; ++Distance)
    {
        const int Pairs = Count - Distance < MaxCount - Total ? Count - Distance : MaxCount - Total;
        for (int i = 0; i < Pairs; ++i, ++Total)
        {
            Weights[Total] = Amplitudes[i + Distance] * Amplitudes[i];
            Positions[Total] = Frequencies[i + Distance] - Frequencies[i];
        }
    }
    *OutCount = Total;
    if (Total < 10) return;

    int Kept = 0;
    for (int i = 0; i < Total; ++i)
    {
        if (!(Weights[i] > 0.0500000007f)) continue;
        Weights[Kept] = Weights[i];
        Positions[Kept] = Positions[i];
        ++Kept;
    }
    *OutCount = Kept;
}

// 8294ddf8
static void ScanPeriods(float Step, float First, float Last, float Base, FBestPeriod* Best, int Count, const float* Weights, const int32_t* Positions)
{
    for (float Period = First; !(Period > Last); Period += Step)
    {
        const int32_t Phase = Truncate(std::fmaf(Period, 4096.0f, 0.5f));
        float Sum = Base;
        for (int i = 0; i < Count; ++i)
            Sum = std::fmaf(CosineTable[(uint32_t(Positions[i]) * uint32_t(Phase) + 0x800000u) >> 24], Weights[i], Sum);
        if (Sum > Best->Score)
        {
            Best->Score = Sum;
            Best->Period = Period;
        }
    }
}

// 8294d030
static int FindPeriod(float Pitch, const float* Weights, const float* Positions, int Count, float* TotalWeight, float* Period, float* Score)
{
    int32_t FixedPositions[100];
    for (int i = 0; i < Count; ++i)
        FixedPositions[i] = Truncate(std::fmaf(Positions[i], 2048.0f, 0.00100000005f) + 0.5f);

    const float* Table;
    int TableCount;
    GetLags(&Table, &TableCount);
    int Nearest = 0;
    float NearestDistance = (Pitch - Table[0]) * (Pitch - Table[0]);
    for (int i = 1; i < TableCount; ++i)
    {
        const float Distance = (Pitch - Table[i]) * (Pitch - Table[i]);
        if (Distance < NearestDistance)
        {
            NearestDistance = Distance;
            Nearest = i;
        }
    }
    float Spacing;
    if (Nearest < 1) Spacing = Table[1] - Table[0];
    else if (Nearest < TableCount - 1) Spacing = (Table[Nearest + 1] - Table[Nearest - 1]) * 0.5f;
    else Spacing = Table[Nearest] - Table[Nearest - 1];

    float Total = 1.00000001e-10f;
    for (int i = 0; i < Count; ++i)
        Total += Weights[i];

    FBestPeriod Best = { Pitch, 0.0f };
    for (float Width = 0.75f; Width >= 0.25f; Width -= 0.5f)
    {
        const float Center = Best.Period;
        const float First = Center - Spacing * Width;
        const float Last = Spacing * Width + Center;
        ScanPeriods(Spacing * (Width * 0.5f), First < MinPitch ? MinPitch : First, Last > MaxPitch ? MaxPitch : Last, Total, &Best, Count, Weights, FixedPositions);
    }
    *TotalWeight = Total;
    *Score = Best.Score * 0.5f / Total;
    *Period = Best.Period;
    return 0;
}

// 8294a0e8
void MeasureVoicing(float* LastRawVoicing, const float* Spectrum, float* Pitch, float* Voicing, float* Amplitudes, const float* Frequencies, int Count, int MaxCount)
{
    const float OldPitch = *Pitch;
    const float Harmonic = 512.0f / OldPitch;
    float Harmonics = OldPitch * 0.16796875f;
    if (Harmonics < 0.0f) Harmonics -= 1.0f;
    int HarmonicCount = Truncate(Harmonics);
    if (HarmonicCount < 5) HarmonicCount = 5;
    float Limit = (float(HarmonicCount) + 0.125f) * Harmonic;
    if (Limit > 160.0f) Limit = 160.0f;
    const int Bins = Truncate(Limit + 0.5f) + 1;
    int Used = 0;
    while (Used < Count && !(Frequencies[Used] > Limit))
        ++Used;

    float NewPitch = OldPitch;
    float Score = 0.0f;
    if (Used > 0)
    {
        int Index;
        float Maximum, SpectrumMaximum;
        FindMaximum(Amplitudes, Used, &Index, &Maximum);
        FindMaximum(Spectrum, Bins, &Index, &SpectrumMaximum);
        if (!(Maximum > SpectrumMaximum)) Maximum = SpectrumMaximum;
        const float Factor = Maximum != 0.0f ? 1.0f / Maximum : 1.0f;
        float Envelope[SpectrumSize];
        FourthRoot(Amplitudes, Used, Factor, Amplitudes);
        FourthRoot(Spectrum, Bins, Factor, Envelope);
        for (int i = 0; i < Used; ++i)
        {
            // peaks below the envelope lose weight quickly.
            const float Level = Envelope[Truncate(Frequencies[i] + 0.5f)];
            if (!(Amplitudes[i] < Level)) continue;
            float Ratio = Amplitudes[i] / Level;
            Ratio *= Ratio;
            Amplitudes[i] = Ratio * Ratio * Amplitudes[i];
        }
        float Weights[100], Positions[100], TotalWeight;
        int PositionCount;
        CombinePeaks(Amplitudes, Frequencies, Used, Weights, Positions, &PositionCount, MaxCount);
        FindPeriod(OldPitch, Weights, Positions, PositionCount, &TotalWeight, &NewPitch, &Score);
    }

    const float LowLimit = std::fmaf(-*LastRawVoicing, 0.5f, 4.5f);
    if (!(Score > 0.0f)) Score = 9.99999997e-07f;
    if (!(Score < 1.0f)) Score = 0.999998987f;
    const float Decibels = float(std::log10(double(1.0f - Score))) * -10.0f;
    float NewVoicing;
    if (Decibels < LowLimit) NewVoicing = 0.0f;
    else if (Decibels > 13.0f) NewVoicing = 1.0f;
    else NewVoicing = (Decibels - LowLimit) / (13.0f - LowLimit);
    *LastRawVoicing = NewVoicing;
    *Pitch = NewPitch;
    *Voicing = NewVoicing;
}

// 8294a018
float SmoothVoicing(float Correlation, float Voicing, float LastVoicing, float Pitch, float LastPitch)
{
    constexpr float Smallest = 0.0714285746f;
    if (!(Correlation > 0.00999999978f)) Voicing = 0.0f;
    if (!(Correlation < 0.449999988f))
    {
        float FromCorrelation = Correlation - 0.449999988f;
        if (Pitch * 0.5f * FromCorrelation < 1.0f) FromCorrelation += Smallest;
        if (FromCorrelation > Voicing) Voicing = FromCorrelation;
    }
    if (!(LastVoicing > Voicing) || LastVoicing < Smallest) return Voicing;
    if (Pitch < LastPitch * 1.25f && Pitch > LastPitch * 0.800000012f)
        Voicing = std::fmaf(Voicing, 0.699999988f, LastVoicing * 0.300000012f);
    if (Voicing < Smallest) Voicing += Smallest;
    return Voicing;
}

}
