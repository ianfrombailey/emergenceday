#pragma once

#include "CodecTypes.h"

namespace VoiceCodec
{

constexpr int EnvelopeBins = 65;
constexpr int MaxHarmonics = 100;

struct FHarmonicPhase
{
    float Phase;
    float Unknown4;
    float LastSpacing;
};

// log2 amplitude and phase of the vocal tract.
struct FEnvelope
{
    float LogAmplitude[EnvelopeBins];
    float Phase[EnvelopeBins];
};

struct FDecoderState
{
    FHarmonicPhase* Phase;
    FEnvelope* Envelope;
    float* Overlap; // 80 samples
    float* LastLogAmplitude;
    float* LastPhase;
    float* HarmonicPhases;
    float* HarmonicAmplitudes;
    float OutputScale;
    float OutputPeak;
    float PitchFactor;
    float PitchOffset; // Hz
    float SpectrumStretch;
    uint16_t SpectrumShift;
    uint16_t SpectrumStart;
    float PitchScale;
    float VoicingScale;
    uint16_t bFrameDone;
    uint16_t bFadeIn;
    int32_t Seed;
    float LastPitch;
    float LastVoicing;
};

// Decoder.cpp
void GetBits(FBitCursor& Cursor, uint8_t* Value, int BitCount);

// Quantize.cpp
void DequantizeShape(const int32_t* Indices, float* Shape, int Count, float Voicing);

// Decoder.cpp
int16_t CreateDecoderState(FDecoderState** State);
int FreeDecoderState(FDecoderState** State);
void DecodeHalfFrame(FDecoderState* State, int16_t* Samples, uint16_t* SampleCount, uint8_t* Bits, uint16_t Capacity, uint16_t* Byte, uint8_t* Bit, FDecodedSpectrum* Spectrum);

}
