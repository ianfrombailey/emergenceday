#include "DecoderTypes.h"

namespace VoiceCodec
{

namespace
{

// one two-stage codebook: the second stage is turned and scaled by an entry that belongs to the first one.
struct FPairCodebook
{
    int FirstCount;
    const float (*First)[2];
    const float (*FirstScale)[2];
    int SecondCount;
    const float (*Second)[2];
    const float (*SecondAlternate)[2];
    int AlternateCount;
    const int32_t* AlternateFor;
};

template <int N1, int N2, int N3>
FPairCodebook MakeCodebook(const float (&First)[N1][2], const float (&FirstScale)[N1][2], const float (&Second)[N2][2], const float (&Alternate)[N2][2], const int32_t (&AlternateFor)[N3])
{
    return { N1, First, FirstScale, N2, Second, Alternate, N3, AlternateFor };
}

// values that are clamped to the table's first entry when the index is out of range.
int ClampIndex(int Index, int Count) { return Index < Count ? Index : 0; }

}

// 82948130
float GetLevel(const float* Table, int Count, int Index)
{
    return Table[ClampIndex(Index, Count)];
}

// 82948148
int FindNearestPair(const float* Point, const float (*Table)[2], int Count)
{
    float Best = 1.0e38f;
    int BestIndex = 0;
    for (int i = 0; i < Count; ++i)
    {
        const float DX = Table[i][0] - Point[0];
        const float DY = Table[i][1] - Point[1];
        const float Distance = std::fmaf(DY, DY, DX * DX);
        if (Distance < Best)
        {
            Best = Distance;
            BestIndex = i;
        }
    }
    return BestIndex;
}

// 829481c0
static void SearchTwoStages(int32_t* Indices, float* Point, int CandidateCount, const FPairCodebook& Book)
{
    float Distances[2] = { 3.40281797e38f, 3.40281797e38f };
    int Candidates[2] = { 0, 0 };
    for (int i = 0; i < Book.FirstCount; ++i)
    {
        const float DX = Point[0] - Book.First[i][0];
        const float DY = Point[1] - Book.First[i][1];
        const float Distance = std::fmaf(DY, DY, DX * DX);
        if (!(Distance < Distances[CandidateCount - 1])) continue;
        int Slot = CandidateCount - 1;
        for (; Slot > 0 && !(Distance > Distances[Slot - 1]); --Slot)
        {
            Distances[Slot] = Distances[Slot - 1];
            Candidates[Slot] = Candidates[Slot - 1];
        }
        Distances[Slot] = Distance;
        Candidates[Slot] = i;
    }

    float Best = 3.40282002e38f;
    float Result[2] = { 0.0f, 0.0f };
    for (int k = 0; k < CandidateCount; ++k)
    {
        const int First = Candidates[k];
        const float* Center = Book.First[ClampIndex(First, Book.FirstCount)];
        const float* Turn = Book.FirstScale[First];
        const float DX = Point[0] - Center[0];
        const float DY = Point[1] - Center[1];
        const float Turned[2] = { std::fmaf(Turn[0], DX, Turn[1] * DY), std::fmaf(Turn[0], DY, -(Turn[1] * DX)) };

        const float (*Second)[2] = Book.Second;
        for (int i = 0; i < Book.AlternateCount; ++i)
        {
            if (Book.AlternateFor[i] == First)
            {
                Second = Book.SecondAlternate;
                break;
            }
        }
        const int SecondIndex = FindNearestPair(Turned, Second, Book.SecondCount);
        const float* Offset = Second[ClampIndex(SecondIndex, Book.SecondCount)];
        const float Inverse = 1.0f / std::fmaf(Turn[0], Turn[0], Turn[1] * Turn[1]);
        const float X = std::fmaf(Turn[0], Offset[0], -(Turn[1] * Offset[1])) * Inverse + Center[0];
        const float Y = std::fmaf(Turn[1], Offset[0], Turn[0] * Offset[1]) * Inverse + Center[1];
        const float EX = Point[0] - X;
        const float EY = Point[1] - Y;
        const float Distance = std::fmaf(EY, EY, EX * EX);
        if (Distance < Best)
        {
            Best = Distance;
            Result[0] = X;
            Result[1] = Y;
            Indices[0] = First;
            Indices[1] = SecondIndex;
        }
    }
    Point[0] = Result[0];
    Point[1] = Result[1];
}

const float* const UnvoicedPredictors[] = { nullptr, PredictorUnvoiced1[0], PredictorUnvoiced2[0], PredictorUnvoiced3[0], PredictorUnvoiced4[0], PredictorUnvoiced5[0] };
const float* const VoicedPredictors[] = { nullptr, PredictorVoiced1[0], PredictorVoiced2[0], PredictorVoiced3[0], PredictorVoiced4[0], PredictorVoiced5[0] };
const FPairCodebook Pair0U = MakeCodebook(Pair0UnvoicedFirst, Pair0UnvoicedScale, Pair0UnvoicedSecond, Pair0UnvoicedSecondAlternate, Pair0UnvoicedAlternateFor);
const FPairCodebook Pair0V = MakeCodebook(Pair0VoicedFirst, Pair0VoicedScale, Pair0VoicedSecond, Pair0VoicedSecondAlternate, Pair0VoicedAlternateFor);
const FPairCodebook Pair1 = MakeCodebook(Pair1First, Pair1Scale, Pair1Second, Pair1SecondAlternate, Pair1AlternateFor);
const FPairCodebook Pair2 = MakeCodebook(Pair2First, Pair2Scale, Pair2Second, Pair2SecondAlternate, Pair2AlternateFor);
const FPairCodebook Pair3 = MakeCodebook(Pair3First, Pair3Scale, Pair3Second, Pair3SecondAlternate, Pair3AlternateFor);

// 82948448
void QuantizeShape(float* Shape, int32_t* Indices, int Count, float Voicing)
{
    const bool bVoiced = Voicing > 0.8f;
    const float* Mean = bVoiced ? ShapeMeanVoiced : ShapeMeanUnvoiced;
    const float* const* Predictors = bVoiced ? VoicedPredictors : UnvoicedPredictors;
    const FPairCodebook* const Books[4] = { bVoiced ? &Pair0V : &Pair0U, &Pair1, &Pair2, &Pair3 };

    float Residual[ShapeCount];
    for (int i = 0; i < Count; ++i)
        Residual[i] = Shape[i] - Mean[i];

    for (int Pair = 0; Pair < ShapeCount / 2; ++Pair)
    {
        // what the quantized pairs before this one already tell.
        float Predicted[2] = { 0.0f, 0.0f };
        const int Known = Pair * 2;
        for (int k = 0; k < 2; ++k)
            for (int j = 0; j < Known; ++j)
                Predicted[k] = std::fmaf(Predictors[Pair][k * Known + j], Residual[j], Predicted[k]);

        float* Point = Residual + Known;
        Point[0] -= Predicted[0];
        Point[1] -= Predicted[1];
        if (Pair < 4)
        {
            SearchTwoStages(Indices + Known, Point, 2, *Books[Pair]);
        }
        else
        {
            const float (*Table)[2] = Pair == 4 ? Pair4 : Pair5;
            const int Index = FindNearestPair(Point, Table, 32);
            Indices[Known] = Index;
            Indices[Known + 1] = 0;
            Point[0] = Table[Index][0];
            Point[1] = Table[Index][1];
        }
        Point[0] += Predicted[0];
        Point[1] += Predicted[1];
    }

    for (int i = 0; i < Count; ++i)
        Shape[i] = Residual[i] + Mean[i];
}

// 8294b420
void DequantizeShape(const int32_t* Indices, float* Shape, int Count, float Voicing)
{
    const bool bVoiced = Voicing > 0.8f;
    const float* Mean = bVoiced ? ShapeMeanVoiced : ShapeMeanUnvoiced;
    const float* const* Predictors = bVoiced ? VoicedPredictors : UnvoicedPredictors;
    const FPairCodebook* const Books[4] = { bVoiced ? &Pair0V : &Pair0U, &Pair1, &Pair2, &Pair3 };
    float Residual[ShapeCount];
    for (int Pair = 0; Pair < ShapeCount / 2; ++Pair)
    {
        const int Known = Pair * 2;
        const int First = Indices[Known];
        float* Point = Residual + Known;
        if (Pair < 4)
        {
            const FPairCodebook& Book = *Books[Pair];
            const float (*Second)[2] = Book.Second;
            for (int i = 0; i < Book.AlternateCount; ++i)
                if (Book.AlternateFor[i] == First) Second = Book.SecondAlternate;
            const float* Turn = Book.FirstScale[First];
            const float* Offset = Second[Indices[Known + 1]];
            const float Inverse = 1.0f / std::fmaf(Turn[0], Turn[0], Turn[1] * Turn[1]);
            Point[0] = std::fmaf(std::fmaf(Turn[0], Offset[0], -(Turn[1] * Offset[1])), Inverse, Book.First[First][0]);
            Point[1] = std::fmaf(std::fmaf(Turn[0], Offset[1], Turn[1] * Offset[0]), Inverse, Book.First[First][1]);
        }
        else
        {
            const float (*Table)[2] = Pair == 4 ? Pair4 : Pair5;
            Point[0] = Table[First][0];
            Point[1] = Table[First][1];
        }
        float Predicted[2] = { 0.0f, 0.0f };
        for (int k = 0; k < 2; ++k)
            for (int j = 0; j < Known; ++j)
                Predicted[k] = std::fmaf(Predictors[Pair][k * Known + j], Residual[j], Predicted[k]);
        Point[0] += Predicted[0];
        Point[1] += Predicted[1];
    }
    for (int i = 0; i < Count; ++i)
        Shape[i] = Residual[i] + Mean[i];
}

// 829486e0
int QuantizeGain(float Gain)
{
    int Best = 0;
    float BestDistance = (Gain - GainLevels[0]) * (Gain - GainLevels[0]);
    for (int i = 1; i < 64; ++i)
    {
        const float Distance = (Gain - GainLevels[i]) * (Gain - GainLevels[i]);
        if (Distance < BestDistance)
        {
            BestDistance = Distance;
            Best = i;
        }
    }
    return Best;
}

// 82948738
int QuantizePitch(float Pitch)
{
    if (!(Pitch > MinPitch)) Pitch = MinPitch;
    if (Pitch > MaxPitch) Pitch = MaxPitch;
    return RoundAwayFromZero(float(5.075173854827881 - std::log(double(Pitch))) * 85.1210938f);
}

// 829487d0
float DequantizePitch(int Index)
{
    return float(std::exp(double(std::fmaf(-float(Index), 0.0117479702f, 5.07517385f))));
}

// 82948820
int QuantizeVoicing(float LastVoicing, float MidVoicing, float Voicing)
{
    int Best = 0;
    float BestDistance = Voicing * Voicing;
    for (int i = 1; i < 8; ++i)
    {
        const float Distance = (Voicing - VoicingLevels[i]) * (Voicing - VoicingLevels[i]);
        if (Distance < BestDistance)
        {
            BestDistance = Distance;
            Best = i;
        }
    }
    // the middle of the frame takes the old or the new level, whichever is closer.
    const float FromLast = LastVoicing - MidVoicing;
    const float FromNew = VoicingLevels[Best] - MidVoicing;
    const int bUseNew = FromNew * FromNew < FromLast * FromLast;
    return bUseNew * 8 + Best;
}

// 829488a0
void DequantizeVoicing(int Index, float LastVoicing, float* MidVoicing, float* Voicing)
{
    const int bUseNew = Index & 8;
    *Voicing = GetLevel(VoicingLevels, 8, Index - bUseNew);
    *MidVoicing = bUseNew ? *Voicing : LastVoicing;
}

// 82944d80
void QuantizeFrame(int32_t* Parameters, FEncoderState* State, FSpeechFrame* Frame)
{
    Parameters[1] = QuantizeVoicing(State->SentVoicing, Frame->MidVoicing, Frame->Voicing);
    DequantizeVoicing(Parameters[1], State->SentVoicing, &Frame->MidVoicing, &Frame->Voicing);
    Parameters[2] = QuantizePitch(Frame->Pitch);
    Frame->Pitch = DequantizePitch(Parameters[2]);
    Parameters[0] = QuantizeGain(Frame->Gain);
    QuantizeShape(Frame->Shape, Parameters + 3, ShapeCount, Frame->Voicing);
    State->SentVoicing = Frame->Voicing;
    State->SentPitch = Frame->Pitch;
}

}
