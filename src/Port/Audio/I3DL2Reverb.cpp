#include "I3DL2Reverb.h"
#include <algorithm>
#include <cmath>

namespace {

float MillibelsToGain(int Millibels) { return std::pow(10.f, static_cast<float>(Millibels) / 2000.f); }

// the coefficient of y += a * (x - y) whose gain at the frequency is Target, by bisection
float OnePoleFor(float Target, float Frequency, int Rate)
{
    if (Target >= 0.999f)
        return 1.f;
    const float W = 2.f * 3.14159265f * std::min(Frequency, Rate * 0.49f) / static_cast<float>(Rate);
    float Low = 0.0001f, High = 1.f;
    for (int i = 0; i < 40; i++)
    {
        const float A = 0.5f * (Low + High);
        const float B = 1.f - A;
        const float Gain = A / std::sqrt(1.f - 2.f * B * std::cos(W) + B * B);
        (Gain > Target ? High : Low) = A;
    }
    return 0.5f * (Low + High);
}

// line lengths in milliseconds, mutually prime enough to keep the echoes from lining up
const float LineMs[8] = { 29.7f, 37.1f, 41.1f, 43.7f, 53.3f, 59.9f, 67.7f, 73.1f };
const float DiffuserMs[4] = { 4.7f, 3.6f, 12.7f, 9.3f };
const float TapMs[6] = { 0.f, 7.1f, 11.3f, 17.9f, 23.3f, 29.1f };
const float TapGain[6] = { 1.f, 0.85f, 0.72f, 0.6f, 0.5f, 0.42f };

}

FI3DL2Reverb::FI3DL2Reverb(int InRate) : Rate(InRate)
{
    PreDelay.Resize(Rate / 2 + Rate / 10);
    for (int i = 0; i < Diffusers; i++)
        Diffuser[i].Resize(static_cast<int>(DiffuserMs[i] * Rate / 1000.f));
    SetParams(FI3DL2Params());
}

void FI3DL2Reverb::SetParams(const FI3DL2Params& InParams)
{
    Params = InParams;
    const float RoomGain = MillibelsToGain(Params.Room);
    ReflectionsGain = RoomGain * MillibelsToGain(Params.Reflections);
    ReverbGain = RoomGain * MillibelsToGain(Params.Reverb);
    bActive = ReflectionsGain > 0.0005f || ReverbGain > 0.0005f;
    InputLowpass = OnePoleFor(MillibelsToGain(Params.RoomHF), Params.HFReference, Rate);
    ReflectionsDelay = static_cast<int>(Params.ReflectionsDelay * Rate);
    LateDelay = static_cast<int>((Params.ReflectionsDelay + Params.ReverbDelay) * Rate);
    for (int t = 0; t < 6; t++)
        TapDelay[t] = ReflectionsDelay + static_cast<int>(TapMs[t] * Rate / 1000.f) + 1;
    DiffuserCoefficient = 0.7f * std::clamp(Params.Diffusion, 0.f, 100.f) / 100.f;

    // lower density spreads the modes out by shortening the lines
    const float Scale = 0.6f + 0.4f * std::clamp(Params.Density, 0.f, 100.f) / 100.f;
    const float Decay = std::max(Params.DecayTime, 0.1f);
    const float DecayHF = Decay * std::clamp(Params.DecayHFRatio, 0.1f, 2.f);
    for (int i = 0; i < Lines; i++)
    {
        const int Length = std::max(1, static_cast<int>(LineMs[i] * Scale * Rate / 1000.f));
        if (static_cast<int>(Line[i].Buffer.size()) != Length)
        {
            Line[i].Resize(Length);
            LineState[i] = 0.f;
        }
        LineFeedback[i] = std::pow(10.f, -3.f * Length / (Decay * Rate));
        const float FeedbackHF = std::pow(10.f, -3.f * Length / (DecayHF * Rate));
        LineDamping[i] = OnePoleFor(std::min(1.f, FeedbackHF / LineFeedback[i]), Params.HFReference, Rate);
    }
}

void FI3DL2Reverb::Process(const float* Send, float* Out, int Frames)
{
    if (!bActive)
        return;
    const float LateScale = ReverbGain * 0.3f;
    const float TapScale = ReflectionsGain * 0.4f;

    // the delay lines' state held in locals for the block. a line read a whole length back reads the slot about to be
    // written, and each tap's read index moves on by one frame with the write, so no index is worked out per read
    struct FRun
    {
        float* Data;
        int Size, Pos;
    };
    FRun Pre = { PreDelay.Buffer.data(), static_cast<int>(PreDelay.Buffer.size()), PreDelay.Pos };
    FRun Diff[Diffusers], Lin[Lines];
    for (int d = 0; d < Diffusers; d++)
        Diff[d] = { Diffuser[d].Buffer.data(), static_cast<int>(Diffuser[d].Buffer.size()), Diffuser[d].Pos };
    for (int i = 0; i < Lines; i++)
        Lin[i] = { Line[i].Buffer.data(), static_cast<int>(Line[i].Buffer.size()), Line[i].Pos };
    // FDelay::Read(Back) after the frame's write: (Pos + 1 - Back) wrapped into the buffer
    auto ReadIndex = [&](int Back) {
        int I = (Pre.Pos + 1 == Pre.Size ? 0 : Pre.Pos + 1) - Back;
        I %= Pre.Size;
        return I < 0 ? I + Pre.Size : I;
    };
    int TapIndex[6];
    for (int t = 0; t < 6; t++)
        TapIndex[t] = ReadIndex(TapDelay[t]);
    int LateIndex = ReadIndex(LateDelay + 1);
    float State = InputState;
    float LineSt[Lines];
    for (int i = 0; i < Lines; i++)
        LineSt[i] = LineState[i];
    const float Coefficient = DiffuserCoefficient;

    for (int f = 0; f < Frames; f++)
    {
        const float In = 0.5f * (Send[f * 2] + Send[f * 2 + 1]);
        State += InputLowpass * (In - State);
        Pre.Data[Pre.Pos] = State;
        if (++Pre.Pos == Pre.Size)
            Pre.Pos = 0;

        float Left = 0.f, Right = 0.f;
        for (int t = 0; t < 6; t++)
        {
            const float Tap = Pre.Data[TapIndex[t]] * TapGain[t];
            if (++TapIndex[t] == Pre.Size)
                TapIndex[t] = 0;
            (t & 1 ? Right : Left) += Tap;
        }
        Left *= TapScale;
        Right *= TapScale;

        float X = Pre.Data[LateIndex];
        if (++LateIndex == Pre.Size)
            LateIndex = 0;
        for (int d = 0; d < Diffusers; d++)
        {
            FRun& R = Diff[d];
            const float Delayed = R.Data[R.Pos];
            const float Y = -Coefficient * X + Delayed;
            R.Data[R.Pos] = X + Coefficient * Y;
            if (++R.Pos == R.Size)
                R.Pos = 0;
            X = Y;
        }

        float Outputs[Lines];
        float Sum = 0.f;
        for (int i = 0; i < Lines; i++)
        {
            const float Delayed = Lin[i].Data[Lin[i].Pos];
            LineSt[i] += LineDamping[i] * (Delayed - LineSt[i]);
            Outputs[i] = LineSt[i] * LineFeedback[i];
            Sum += Outputs[i];
        }
        // householder mixing keeps the network lossless before the per line decay
        const float Mix = 2.f / Lines * Sum;
        for (int i = 0; i < Lines; i++)
        {
            FRun& R = Lin[i];
            R.Data[R.Pos] = Outputs[i] - Mix + X;
            if (++R.Pos == R.Size)
                R.Pos = 0;
            (i & 1 ? Right : Left) += Outputs[i] * LateScale;
        }
        Out[f * 2] += Left;
        Out[f * 2 + 1] += Right;
    }

    InputState = State;
    for (int i = 0; i < Lines; i++)
        LineState[i] = LineSt[i];
    PreDelay.Pos = Pre.Pos;
    for (int d = 0; d < Diffusers; d++)
        Diffuser[d].Pos = Diff[d].Pos;
    for (int i = 0; i < Lines; i++)
        Line[i].Pos = Lin[i].Pos;
}
