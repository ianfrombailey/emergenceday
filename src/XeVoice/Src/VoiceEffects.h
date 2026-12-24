// the effect behind the mix of all voices. it hands the sound of each player here to that player's headset.
#pragma once

#include <atomic>

#include "VoiceEngine.h"
#include "XeAudioXdk.h"

namespace XeVoice
{
class MixTapEffect final : public Xdk::XAudioCustomEffect { // 0x181c bytes, vtable 82bb541c
public:
    static constexpr u8 Id = 0x7f;

    static s32 QuerySize(const void* context, u32& size);
    static s32 Create(const void* context, void* memory, Xdk::XAudioCustomEffect*& effect);

    void AddRef() override { ++References; }
    void Release() override { --References; } // 829405f8, the sound system frees the memory
    s32 GetInfo(u8& maxInstances, u8& flags) override;
    s32 GetParameter(u8 id, Xdk::XAudioParameterType type, void* value) override;
    s32 SetParameter(u8 id, Xdk::XAudioParameterType type, const void* value) override;
    s32 GetContext(void*& context) override;
    s32 Process(Xdk::XAudioFrame* input, Xdk::XAudioFrame* output) override;

private:
    static constexpr u32 FramesPerBlock = 3;
    static constexpr u32 BlockSamples = FramesPerBlock * Xdk::XAudioFrame::SamplesPerChannel;

    explicit MixTapEffect(Engine* engine) : Owner(engine) {}

    std::atomic<u32> References{1};                    // 0x04
    Engine* Owner;                                     // 0x08
    s16 Blocks[EngineSettings::MaxLocal][BlockSamples]; // 0x0c
    u32 NumFrames[EngineSettings::MaxLocal] = {};      // 0x180c
};
}  // namespace XeVoice
