#pragma once

#include "VoiceCodec.h"
#include "CodecTables.h"

#include <cmath>
#include <cstring>
#include <utility>

// state and helpers shared by the encoder and the decoder.

namespace VoiceCodec
{

constexpr float SampleRate = 8000.0f;
constexpr float MinPitch = 8.0f; // periods in samples
constexpr float MaxPitch = 160.0f;
constexpr int ParameterCount = 17;
constexpr int LagCount = 74;
constexpr int SpectrumSize = 256;

struct FCallbacks
{
    FAllocate Allocate;
    FFree Free;
    FSet Set;
    FCopy Copy;
    FMathFunction Cosine;
    FMathFunction Sine;

    bool AreSet() const { return Allocate && Free && Set && Copy && Cosine && Sine; }
};

extern FCallbacks Callbacks;

// float to int as the console does it: toward zero, clamped, nan gives the lowest value.
inline int32_t Truncate(double Value)
{
    if (!(Value > -2147483648.0)) return INT32_MIN;
    if (Value >= 2147483647.0) return INT32_MAX;
    return int32_t(Value);
}

inline int64_t Truncate64(double Value)
{
    if (!(Value > -9223372036854775808.0)) return INT64_MIN;
    if (Value >= 9223372036854775807.0) return INT64_MAX;
    return int64_t(Value);
}

inline int32_t FloatBits(float Value)
{
    int32_t Bits;
    std::memcpy(&Bits, &Value, sizeof(Bits));
    return Bits;
}

inline int32_t RoundAwayFromZero(float Value)
{
    return Truncate(Value > 0.0f ? Value + 0.5f : Value - 0.5f);
}

// samples of the last frames.
struct FSampleRing
{
    static constexpr int Size = 371;

    int32_t Capacity;
    int32_t WritePosition;
    float Samples[Size];
};

struct FPitchTracker
{
    float Pitch;
    float Score;
};

// allocated and freed by the encoder, nothing reads it.
struct FUnusedHistory
{
    float Value;
    float Sum;
    float* History;
};

// where in the next frame the energy moves.
struct FOnsetFinder
{
    float Energy[4];
    float Product[4];
    float EnergySum;
    float ProductSum;
    int32_t Index;
    int32_t Position;
};

// changes of the voice that a player can choose.
struct FVoiceMask
{
    float VoicingScale;
    float PitchScale;
    float PitchFactor;
    float PitchOffset; // Hz
    int16_t SpectrumShift;
    float SpectrumStretch;
    int16_t SpectrumStart;
};

struct FNoiseFloor
{
    float Energy;
    float Threshold;
    float HangoverScale;
    int16_t LoudFrames;
    int16_t QuietFrames;
    int8_t Updates;
    uint8_t bAboveThreshold;
    uint8_t bLoud;
    int8_t bActive;
};

// slow histogram of the level in steps of 8 dB/8.
struct FLevelHistogram
{
    static constexpr int BinCount = 33;

    float* Bins;
    float Level;
    int16_t IdleFrames;
};

struct FLevelControl
{
    FNoiseFloor* Noise;
    FLevelHistogram* Histogram;
    float Energy;
    float Voicing;
    uint16_t Gain;
    int16_t TargetLevel;
    int16_t ActiveLevel;
    int16_t Hangover;
    int16_t bActive;
    uint8_t bComputeGain;
};

// the parameters of 20 ms of speech. the first pair belongs to the middle of the frame.
struct FSpeechFrame
{
    float MidPitch;
    float MidVoicing;
    float Pitch;
    float Voicing;
    float Gain; // log2
    float Shape[ShapeCount]; // arcsines of the reflection coefficients
};

struct FEncoderState
{
    FSampleRing* Ring;
    float LastRawVoicing;
    FPitchTracker* PitchTracker;
    FUnusedHistory* History;
    FOnsetFinder* OnsetFinder;
    float LastCorrelation;
    int32_t bEnabled;
    int32_t LastMode;
    int32_t Mode;
    float Energy;
    float LastVoicing;
    float LastPitch;
    float SentVoicing;
    float SentPitch;
    int32_t Rate;
    int32_t bUseMask;
    FVoiceMask* Mask;
    FLevelControl* LevelControl;
};

// bits go in and out of a ring of bytes, lowest bit first.
struct FBitCursor
{
    uint8_t* Bits;
    uint16_t Capacity;
    uint16_t* Byte;
    uint8_t* Bit;
};

// BitPack.cpp
void PutBits(FBitCursor& Cursor, int16_t Value, int BitCount);
void PackParameters(int32_t* Parameters, uint8_t* Bits, uint16_t* Byte, uint8_t* Bit, uint16_t Capacity, uint16_t Flag);

// Quantize.cpp
float GetLevel(const float* Table, int Count, int Index);
int FindNearestPair(const float* Point, const float (*Table)[2], int Count);
int QuantizeGain(float Gain);
int QuantizePitch(float Pitch);
float DequantizePitch(int Index);
int QuantizeVoicing(float LastVoicing, float MidVoicing, float Voicing);
void DequantizeVoicing(int Index, float LastVoicing, float* MidVoicing, float* Voicing);
void QuantizeShape(float* Shape, int32_t* Indices, int Count, float Voicing);
void QuantizeFrame(int32_t* Parameters, FEncoderState* State, FSpeechFrame* Frame);

// Dsp.cpp
void WriteRing(FSampleRing* Ring, int Offset, int Count, const float* Source);
void ReadRing(const FSampleRing* Ring, int Offset, int Count, float* Dest);
void ForwardRealFft(float* Re, float* Im, int Size);
void InverseRealFft(float* Re, float* Im, int Size);
void TransformCentered(const float* Source, int Count, int Log2Size, float* Re, float* Im);
void SplitSpectrum(float* Re, float* Im, int Size);
void JoinSpectrum(float* Re, float* Im, int Size);
void Fft(float* Re, float* Im, int Size);
float DotProduct(const float* A, const float* B, int Count);
void PowerSpectrum(const float* Re, const float* Im, int Count, float* Power);
void Scale(const float* Source, int Count, float Factor, float* Dest);
void FindMaximum(const float* Values, int Count, int* Index, float* Maximum);
void ApplyHammingWindow(float* Samples, int Count);
float ApproximateLog2(float Value);
void FourthRoot(const float* Source, int Count, float Factor, float* Dest);
void SolveLevinson(const float* Correlation, int Order, float* Lpc, float* Reflection, float* Error);
void ExpandBandwidth(const float* Source, float* Dest, int Order, float Factor);
void FindPeaks(const float* Values, int First, int End, int MaxCount, int* Peaks, int* Count);
float FitParabola(float Left, float Middle, float Right, float* Maximum);

// PitchSearch.cpp
void GetLags(const float** Table, int* Count);
int FindSpectrumEnd(const float* Power, int Count);
float SearchPitch(const float* Re, const float* Im, FPitchTracker* Tracker);
float AnalyzePitch(const FSampleRing* Ring, FPitchTracker* Tracker, float* Energy);
float FindMiddlePitch(float LastPitch, float Pitch, float LastVoicing, float Voicing);
float RefinePitch(const float* Samples, int Count, float Pitch, float* Correlation, float Range);
void MeasureVoicing(float* LastRawVoicing, const float* Spectrum, float* Pitch, float* Voicing, float* Amplitudes, const float* Frequencies, int Count, int MaxCount);
float SmoothVoicing(float Correlation, float Voicing, float LastVoicing, float Pitch, float LastPitch);

// LevelControl.cpp
int UpdateLevelControl(FLevelControl* Control, float Energy, float Voicing);

// Encoder.cpp
int16_t CreateEncoderState(FEncoderState** State, int Rate);
int FreeEncoderState(FEncoderState** State);
int AnalyzeFrame(const int16_t* Samples, FEncoderState* State, FSpeechFrame* Frame);
int GetWindowLength(float Pitch);

}
