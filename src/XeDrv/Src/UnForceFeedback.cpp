// the motors of a controller follow the samples of a waveform.
#include <cmath>

#include "UnMath.h"
#include "XeDrv.h"
#include "XeDrvXdk.h"

IMPLEMENT_CLASS(UXnaForceFeedbackManager)

// 825a64a0
UXnaForceFeedbackManager::UXnaForceFeedbackManager()
{
    bAllowsForceFeedback = 1;
    ScaleAllWaveformsBy = 1.f;
}

// 825a6588
void UXnaForceFeedbackManager::ApplyForceFeedback(INT controllerId, FLOAT deltaTime)
{
    Xdk::XInputVibration vibration;
    GetForceFeedbackAmplitudes(deltaTime, vibration.LeftMotorSpeed, vibration.RightMotorSpeed);
    Xdk::XInputSetState(controllerId, vibration);
}

// 825a6960
void UXnaForceFeedbackManager::ClearForceFeedback(INT controllerId) { Xdk::XInputSetState(controllerId, {0, 0}); }

// 825a65c8
void UXnaForceFeedbackManager::GetForceFeedbackAmplitudes(FLOAT deltaTime, WORD& left, WORD& right)
{
    left = right = 0;
    if (!FFWaveform || bIsPaused)
        return;
    Tick(deltaTime);
    if (!FFWaveform)
        return;
    const FWaveformSample& sample = FFWaveform->Samples(CurrentSample);
    left = EvaluateFunction(sample.LeftFunction, sample.LeftAmplitude, deltaTime, sample.Duration);
    right = EvaluateFunction(sample.RightFunction, sample.RightAmplitude, deltaTime, sample.Duration);
    if (ScaleAllWaveformsBy != 1.f) {
        left = static_cast<WORD>(static_cast<INT>(left * ScaleAllWaveformsBy));
        right = static_cast<WORD>(static_cast<INT>(right * ScaleAllWaveformsBy));
    }
}

// 825a6710: the sines take the time of the frame and not the time since the start, as the console does
WORD UXnaForceFeedbackManager::EvaluateFunction(BYTE function, BYTE amplitude, FLOAT deltaTime, FLOAT duration) const
{
    constexpr INT fullSpeed = 655; // for one percent
    constexpr DOUBLE pi = 3.14159265358979323846;
    const auto toSpeed = [&](DOUBLE part) { return static_cast<WORD>(static_cast<INT>(part * amplitude * fullSpeed)); };
    switch (function) {
    case WF_Constant:
        return static_cast<WORD>(amplitude * fullSpeed);
    case WF_LinearIncreasing:
        return toSpeed(ElapsedTime / duration);
    case WF_LinearDecreasing:
        return toSpeed(1.f - ElapsedTime / duration);
    case WF_Sin0to90:
        return toSpeed(std::sin(deltaTime / duration * (pi / 2)));
    case WF_Sin90to180:
        return toSpeed(std::sin((deltaTime / duration + 1.0) * (pi / 2)));
    case WF_Sin0to180:
        return toSpeed(std::sin(deltaTime / duration * pi));
    case WF_Noise:
        return static_cast<WORD>(static_cast<INT>(static_cast<FLOAT>(amplitude * fullSpeed) * static_cast<FLOAT>(appRand()) * (1.f / 32767.f)));
    default:
        return 0;
    }
}
