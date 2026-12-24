// the equalizer that runs in xaudio's own thread.
#pragma once

#include "XeAudioEffects.h"

class FXeEqualizer final : public Xdk::XAudioCustomEffect { // 0xa4 bytes
public:
    static s32 QuerySize(const void* context, u32& size);                                  // 824a2910
    static s32 Create(const void* context, void* memory, Xdk::XAudioCustomEffect*& effect); // 824a2920

    explicit FXeEqualizer(void* context); // 824a1ed8
    void AddRef() override { NumRefs++; }  // 824a2990
    void Release() override { NumRefs--; } // 824a29a8, its memory belongs to xaudio
    s32 GetInfo(u8& maxInstances, u8& flags) override;
    s32 GetParameter(u8 id, Xdk::XAudioParameterType type, void* value) override;
    s32 SetParameter(u8 id, Xdk::XAudioParameterType type, const void* value) override;
    s32 GetContext(void*& context) override;
    s32 Process(Xdk::XAudioFrame* input, Xdk::XAudioFrame* output) override;

private:
    struct FShelf {
        UBOOL bIsOn;       // 0x00
        FLOAT Tangent;     // 0x04
        FLOAT Gain;        // 0x08
        FLOAT Mix;         // 0x0c
        FLOAT Coefficient; // 0x10
    };
    struct FPeak {
        UBOOL bIsOn;       // 0x00
        FLOAT Coefficient; // 0x04
        FLOAT Tangent;     // 0x08
        FLOAT Gain;        // 0x0c
        FLOAT Mix;         // 0x10
        FLOAT Shift;       // 0x14
    };
    void SetCoefficients(const FEqualizerSettings& settings); // 824a26a8

    void* Context;               // 0x04
    INT NumRefs = 1;             // 0x08
    FEqualizerSettings Current;  // 0x0c
    FEqualizerSettings Target;   // 0x28
    UBOOL bHasNewTarget = 0;     // 0x44
    UBOOL bNeedsReset = 0;       // 0x48, nothing sets it
    FShelf High;                 // 0x4c
    FPeak Peak;                  // 0x60
    FShelf Low;                  // 0x78
    FLOAT PeakInputs[2] = {};    // 0x8c, the last two samples
    FLOAT PeakOutputs[2] = {};   // 0x94
    FLOAT HighState = 0.f;       // 0x9c
    FLOAT LowState = 0.f;        // 0xa0
};
