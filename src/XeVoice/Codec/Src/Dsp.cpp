#include "CodecTypes.h"

namespace VoiceCodec
{

namespace
{

int WrapPosition(const FSampleRing* Ring, int Offset)
{
    return (Offset % Ring->Capacity + Ring->WritePosition + Ring->Capacity) % Ring->Capacity;
}

}

// 829495a8
void WriteRing(FSampleRing* Ring, int Offset, int Count, const float* Source)
{
    const int Start = WrapPosition(Ring, Offset);
    const int UntilEnd = Ring->Capacity - Start;
    if (UntilEnd >= Count)
    {
        Callbacks.Copy(Ring->Samples + Start, Source, Count * sizeof(float));
    }
    else
    {
        Callbacks.Copy(Ring->Samples + Start, Source, UntilEnd * sizeof(float));
        Callbacks.Copy(Ring->Samples, Source + UntilEnd, (Count - UntilEnd) * sizeof(float));
    }
    Ring->WritePosition = WrapPosition(Ring, Count);
}

// 829496c8
// the offset is that of the middle of the block, counted back from the newest sample.
void ReadRing(const FSampleRing* Ring, int Offset, int Count, float* Dest)
{
    const int Start = WrapPosition(Ring, -(((Count + 1) >> 1) + Offset));
    const int UntilEnd = Ring->Capacity - Start;
    if (UntilEnd >= Count)
    {
        Callbacks.Copy(Dest, Ring->Samples + Start, Count * sizeof(float));
    }
    else
    {
        Callbacks.Copy(Dest, Ring->Samples + Start, UntilEnd * sizeof(float));
        Callbacks.Copy(Dest + UntilEnd, Ring->Samples, (Count - UntilEnd) * sizeof(float));
    }
}

// 829497a8
// even samples in Re and odd ones in Im, gives Size / 2 + 1 bins.
void ForwardRealFft(float* Re, float* Im, int Size)
{
    Fft(Re, Im, Size / 2);
    SplitSpectrum(Re, Im, Size / 2);
}

// 829497e8
void InverseRealFft(float* Re, float* Im, int Size)
{
    JoinSpectrum(Re, Im, Size / 2);
    Fft(Im, Re, Size / 2);
}

// 82949828
// puts the middle of the block at time zero and fills up with zeros.
void TransformCentered(const float* Source, int Count, int Log2Size, float* Re, float* Im)
{
    const int Quarter = Count >> 2;
    const int Tail = SpectrumSize - Quarter;
    for (int i = 0; i < Quarter; ++i)
    {
        Re[Tail + i] = *Source++;
        Im[Tail + i] = *Source++;
    }
    int Filled = 0;
    for (const int Pairs = (Count - Quarter * 2) >> 1; Filled < Pairs; ++Filled)
    {
        Re[Filled] = *Source++;
        Im[Filled] = *Source++;
    }
    if (Count & 1)
    {
        Re[Filled] = *Source;
        Im[Filled] = 0.0f;
        ++Filled;
    }
    for (; Filled < Tail; ++Filled)
    {
        Re[Filled] = 0.0f;
        Im[Filled] = 0.0f;
    }
    const int Size = 1 << Log2Size;
    Fft(Re, Im, Size / 2);
    SplitSpectrum(Re, Im, Size / 2);
}

// 8294cad0
// turns the transform of Size complex values into the one of 2 * Size real values.
void SplitSpectrum(float* Re, float* Im, int Size)
{
    const float R = Re[0], I = Im[0];
    Re[0] = I + R;
    Im[0] = 0.0f;
    Re[Size] = R - I;
    Im[Size] = 0.0f;

    const float (*Twiddle)[2] = Size == 256 ? RealTwiddles256 : RealTwiddles64;
    for (int i = 1, j = Size - 1; i < Size / 2; ++i, --j, ++Twiddle)
    {
        const float C = (*Twiddle)[0], S = (*Twiddle)[1];
        const float SumIm = (Im[j] + Im[i]) * 0.5f;
        const float DiffIm = (Im[i] - Im[j]) * 0.5f;
        const float DiffRe = (Re[i] - Re[j]) * 0.5f;
        const float SumRe = (Re[j] + Re[i]) * 0.5f;
        const float A = std::fmaf(DiffRe, C, -(SumIm * S));
        const float B = std::fmaf(SumIm, C, DiffRe * S);
        Im[i] = DiffIm - A;
        Re[i] = B + SumRe;
        Re[j] = SumRe - B;
        Im[j] = -(A + DiffIm);
    }
    const int Middle = Size / 2 > 1 ? Size / 2 : 1;
    Im[Middle] = -Im[Middle];
}

// 8294cbf0
void JoinSpectrum(float* Re, float* Im, int Size)
{
    const float SumRe0 = Re[Size] + Re[0];
    const float SumIm0 = Im[Size] + Im[0];
    const float DiffRe0 = Re[0] - Re[Size];
    const float DiffIm0 = Im[0] - Im[Size];
    Re[0] = SumRe0 - SumIm0;
    Im[0] = DiffIm0 + DiffRe0;

    const int Half = Size / 2;
    Re[Half] *= 2.0f;
    Im[Half] *= 2.0f;
    const float (*Twiddle)[2] = Size == 256 ? RealTwiddles256 : RealTwiddles64;
    for (int i = 1, j = Size - 1; i < Half; ++i, --j, ++Twiddle)
    {
        const float C = (*Twiddle)[0], S = (*Twiddle)[1];
        const float DiffRe = Re[i] - Re[j];
        const float SumRe = Re[j] + Re[i];
        const float SumIm = Im[j] + Im[i];
        const float DiffIm = Im[i] - Im[j];
        const float A = std::fmaf(S, SumIm, C * DiffRe);
        const float B = std::fmaf(C, SumIm, -(S * DiffRe));
        Im[i] = A + DiffIm;
        Re[i] = SumRe - B;
        Re[j] = B + SumRe;
        Im[j] = -(DiffIm - A);
    }
}

// 8294cd18
// complex transform in place, radix 4, for 256 or 64 points.
void Fft(float* Re, float* Im, int Size)
{
    const float (*Twiddles)[6][4] = Size == 256 ? FftTwiddles : FftTwiddles + 16;
    int BlockCount = 1;
    for (int BlockSize = Size; BlockSize > 4; BlockSize >>= 2)
    {
        const int Quarter = BlockSize >> 2;
        for (int Block = 0; Block < BlockCount; ++Block)
        {
            float* R0 = Re + Block * BlockSize;
            float* I0 = Im + Block * BlockSize;
            float* R1 = R0 + Quarter, *R2 = R1 + Quarter, *R3 = R2 + Quarter;
            float* I1 = I0 + Quarter, *I2 = I1 + Quarter, *I3 = I2 + Quarter;
            for (int i = 0; i < Quarter; ++i)
            {
                // the groups of four twiddles are stored from the end of the block to its start.
                const float (*W)[4] = Twiddles[Quarter / 4 - 1 - (i >> 2)];
                const int k = i & 3;
                const float SumI13 = I3[i] + I1[i], DiffI13 = I1[i] - I3[i];
                const float SumR13 = R3[i] + R1[i], DiffR13 = R1[i] - R3[i];
                const float SumI02 = I2[i] + I0[i], DiffI02 = I0[i] - I2[i];
                const float SumR02 = R2[i] + R0[i], DiffR02 = R0[i] - R2[i];

                const float AI = SumI02 - SumI13, AR = SumR02 - SumR13;
                const float BI = DiffI02 - DiffR13, BR = DiffI13 + DiffR02;
                const float CI = DiffI02 + DiffR13, CR = DiffR02 - DiffI13;
                I0[i] = SumI13 + SumI02;
                R0[i] = SumR13 + SumR02;
                I1[i] = std::fmaf(AR, W[1][k], AI * W[0][k]);
                R1[i] = std::fmaf(AR, W[0][k], -(AI * W[1][k]));
                I2[i] = std::fmaf(BR, W[3][k], BI * W[2][k]);
                R2[i] = std::fmaf(BR, W[2][k], -(BI * W[3][k]));
                I3[i] = std::fmaf(CR, W[5][k], CI * W[4][k]);
                R3[i] = std::fmaf(CR, W[4][k], -(CI * W[5][k]));
            }
        }
        Twiddles += Quarter / 4;
        BlockCount <<= 2;
    }

    for (int Block = 0; Block < BlockCount; ++Block)
    {
        float* R = Re + Block * 4;
        float* I = Im + Block * 4;
        const float SumR02 = R[2] + R[0], DiffR02 = R[0] - R[2];
        const float SumR13 = R[3] + R[1], DiffR13 = R[1] - R[3];
        const float SumI02 = I[2] + I[0], DiffI02 = I[0] - I[2];
        const float SumI13 = I[3] + I[1], DiffI13 = I[1] - I[3];
        R[0] = SumR13 + SumR02;
        R[1] = SumR02 - SumR13;
        I[1] = SumI02 - SumI13;
        I[0] = SumI13 + SumI02;
        R[2] = DiffI13 + DiffR02;
        R[3] = DiffR02 - DiffI13;
        I[2] = DiffI02 - DiffR13;
        I[3] = DiffI02 + DiffR13;
    }

    // bit reversed order.
    for (int i = 1, j = Size / 2; i < Size - 1; ++i)
    {
        if (i > j)
        {
            const float R = Re[i], I = Im[i];
            Re[i] = Re[j];
            Im[i] = Im[j];
            Re[j] = R;
            Im[j] = I;
        }
        int Bit = Size;
        do
        {
            Bit >>= 1;
            j ^= Bit;
        } while (j < Bit);
    }
}

// 82949980
float DotProduct(const float* A, const float* B, int Count)
{
    float Sum = 0.0f;
    for (int i = 0; i < Count; ++i)
        Sum = std::fmaf(A[i], B[i], Sum);
    return Sum;
}

// 829499b0
void PowerSpectrum(const float* Re, const float* Im, int Count, float* Power)
{
    for (int i = 0; i < Count; ++i)
        Power[i] = std::fmaf(Im[i], Im[i], Re[i] * Re[i]);
}

// 829499e8
void Scale(const float* Source, int Count, float Factor, float* Dest)
{
    for (int i = 0; i < Count; ++i)
        Dest[i] = Source[i] * Factor;
}

// 82949a10
void FindMaximum(const float* Values, int Count, int* Index, float* Maximum)
{
    // compares the bits as integers: below zero their order is turned around.
    const auto Key = [](float Value) { const int32_t Bits = FloatBits(Value); return Bits < 0 ? Bits ^ 0x7fffffff : Bits; };
    int Best = 0;
    int32_t BestKey = Key(Values[0]);
    for (int i = 1; i < Count; ++i)
    {
        const int32_t New = Key(Values[i]);
        if (New > BestKey)
        {
            BestKey = New;
            Best = i;
        }
    }
    *Index = Best;
    *Maximum = Values[Best];
}

// 82949c18
// the window is divided by half its length. its cosine comes from a recurrence.
void ApplyHammingWindow(float* Samples, int Count)
{
    const int Half = Count >> 1;
    const float Norm = 2.0f / float(Count);
    const float Amplitude = Norm * 0.460000008f;
    const float Base = Norm * 0.540000021f;
    const float Cosine = float(Callbacks.Cosine(double(6.28318548f / float(Count - 1))));
    const float TwoCosine = Cosine * 2.0f;
    float Previous = Amplitude;
    float Current = Cosine * Amplitude;

    float* Front = Samples;
    float* Back = Samples + Count - 1;
    const float Edge = Base - Amplitude;
    *Front++ *= Edge;
    *Back-- *= Edge;
    for (int i = 1; i < Half || i < 2; ++i)
    {
        const float Weight = Base - Current;
        *Front++ *= Weight;
        *Back-- *= Weight;
        const float Next = std::fmaf(Current, TwoCosine, -Previous);
        Previous = Current;
        Current = Next;
    }
    if (Count & 1) *Front *= Base + Amplitude;
}

// 82949ed0
// straight lines between the powers of two.
float ApproximateLog2(float Value)
{
    const int32_t Bits = FloatBits(Value);
    const int32_t MantissaBits = (Bits & 0x7fffff) | 0x3f800000;
    float Mantissa;
    std::memcpy(&Mantissa, &MantissaBits, sizeof(Mantissa));
    const float Exponent = float((Bits >> 23 & 0xff) - 127 + 1);
    return std::fmaf(std::fmaf(Mantissa, 0.5f, -1.0f), 2.0f, Exponent);
}

// 82949f30
void FourthRoot(const float* Source, int Count, float Factor, float* Dest)
{
    float LastScaled = 0.0f;
    for (int i = 0; i < Count || i == 0; ++i)
    {
        const float Scaled = Source[i] * Factor;
        if (i > 0 && Scaled == LastScaled)
        {
            Dest[i] = Dest[i - 1];
            continue;
        }
        LastScaled = Scaled;
        float X = Scaled + 1.00000001e-07f;
        float Root = 1.0f;
        while (X < 0.100000001f)
        {
            X *= 10.0f;
            Root *= 0.562341332f;
        }
        Dest[i] = std::fmaf(std::fmaf(-X, 0.480156243f, 1.00009716f), X, 0.464491546f) * Root;
    }
}

// 8294a8b0
void SolveLevinson(const float* Correlation, int Order, float* Lpc, float* Reflection, float* Error)
{
    float Residual = Correlation[0];
    if (Residual == 0.0f) Residual = 9.99999991e-38f;

    // the two buffers take turns, the last pass writes the caller's.
    float Local[24];
    float* Current = Order & 1 ? Local : Lpc;
    float* Next = Order & 1 ? Lpc : Local;
    Current[0] = 1.0f;
    Next[0] = 1.0f;
    for (int i = 0; i < Order; ++i)
    {
        float Sum = 0.0f;
        for (int j = 0; j <= i; ++j)
            Sum = std::fmaf(Current[j], Correlation[i + 1 - j], Sum);
        float K = Sum / Residual;
        if (K > 0.999899983f) K = 0.999899983f;
        if (K < -0.999899983f) K = -0.999899983f;
        Reflection[i] = K;
        Next[i + 1] = -K;
        for (int j = 1; j <= i; ++j)
            Next[j] = std::fmaf(-Current[i + 1 - j], K, Current[j]);
        Residual *= std::fmaf(-K, K, 1.0f);
        std::swap(Current, Next);
    }
    *Error = Residual;
}

// 8294af60
void ExpandBandwidth(const float* Source, float* Dest, int Order, float Factor)
{
    float Power = 1.0f;
    for (int i = 0; i <= Order; ++i)
    {
        Dest[i] = Source[i] * Power;
        Power *= Factor;
    }
}

// 8294ad50
void FindPeaks(const float* Values, int First, int End, int MaxCount, int* Peaks, int* Count)
{
    int Found = 0;
    for (int i = First + 1; i < End - 1; ++i)
    {
        if (Values[i] < Values[i - 1] || !(Values[i] > Values[i + 1])) continue;
        *Peaks++ = i++;
        if (++Found == MaxCount) break;
    }
    *Count = Found;
}

// 8294adc0
// top of the parabola through three neighbours, returns its offset from the middle one.
float FitParabola(float Left, float Middle, float Right, float* Maximum)
{
    const float Curve = std::fmaf(Left + Right, 0.5f, -Middle);
    const float Slope = (Right - Left) * 0.5f;
    float Offset = 0.0f;
    if (Curve != 0.0f) Offset = -(Slope / (Curve * 2.0f));
    *Maximum = std::fmaf(std::fmaf(Offset, Curve, Slope), Offset, Middle);
    return Offset;
}

}
