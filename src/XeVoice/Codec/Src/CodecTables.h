#pragma once

#include <cstdint>

// constant tables of the codec, generated from the image.

namespace VoiceCodec
{

extern const int16_t ParameterBits[17]; // bits of each parameter of a frame
extern const float AnalysisWindow[146]; // rising half of the window of the pitch search
extern const float VoicingLevels[8];
extern const float GainLevels[64]; // log2 of the gain
extern const float ShapeMeanVoiced[12];
extern const float ShapeMeanUnvoiced[12];
extern const float PredictorVoiced1[2][2]; // pair 1 from the pairs before it
extern const float PredictorVoiced2[2][4];
extern const float PredictorVoiced3[2][6];
extern const float PredictorVoiced4[2][8];
extern const float PredictorVoiced5[2][10];
extern const float PredictorUnvoiced1[2][2]; // pair 1 from the pairs before it
extern const float PredictorUnvoiced2[2][4];
extern const float PredictorUnvoiced3[2][6];
extern const float PredictorUnvoiced4[2][8];
extern const float PredictorUnvoiced5[2][10];
extern const float Pair0VoicedFirst[32][2];
extern const float Pair0VoicedScale[32][2];
extern const float Pair0VoicedSecond[32][2];
extern const float Pair0VoicedSecondAlternate[32][2];
extern const int32_t Pair0VoicedAlternateFor[11];
extern const float Pair0UnvoicedFirst[32][2];
extern const float Pair0UnvoicedScale[32][2];
extern const float Pair0UnvoicedSecond[32][2];
extern const float Pair0UnvoicedSecondAlternate[32][2];
extern const int32_t Pair0UnvoicedAlternateFor[11];
extern const float Pair1First[32][2];
extern const float Pair1Scale[32][2];
extern const float Pair1Second[16][2];
extern const float Pair1SecondAlternate[16][2];
extern const int32_t Pair1AlternateFor[14];
extern const float Pair2First[32][2];
extern const float Pair2Scale[32][2];
extern const float Pair2Second[8][2];
extern const float Pair2SecondAlternate[8][2];
extern const int32_t Pair2AlternateFor[13];
extern const float Pair3First[32][2];
extern const float Pair3Scale[32][2];
extern const float Pair3Second[4][2];
extern const float Pair3SecondAlternate[4][2];
extern const int32_t Pair3AlternateFor[12];
extern const float Pair4[32][2];
extern const float Pair5[32][2];
extern const float Lags[74]; // coarse pitch periods in samples
extern const float CosineTable[256]; // one period
extern const float HarmonicLobe[224]; // main lobe of the window in steps of 1/32 bin
extern const float RealTwiddles256[127][2]; // cos and -sin
extern const float RealTwiddles64[31][2];
extern const float FftTwiddles[21][6][4]; // 16 groups for 256 points, 4 for 64 and 1 for 16
extern const float SineTable[256]; // one period
extern const float CepstrumWeights[44]; // interpolation and 1 / n for each coefficient
extern const float PitchLimits[5];
extern const float PitchBias[6]; // log2 loudness correction, one more than there are limits

}
