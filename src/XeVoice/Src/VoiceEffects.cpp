#include "VoiceEffects.h"

#include <algorithm>
#include <iterator>
#include <memory>
#include <new>

namespace XeVoice
{
namespace
{
// 82bb53a4: the effects of the sound system itself come first
const Xdk::XAudioEffectRegistration LibraryEffects[] = {
    {0, Xdk::XAudioQueryEffectSize0, Xdk::XAudioCreateEffect0},
    {1, Xdk::XAudioQueryEffectSize1, Xdk::XAudioCreateEffect1},
    {2, Xdk::XAudioQueryEffectSize2, Xdk::XAudioCreateEffect2},
    {MixTapEffect::Id, MixTapEffect::QuerySize, MixTapEffect::Create},
};
}  // namespace

// 8293e4e8, 8293e718
s32 InitializeAudio(const AudioInitializer* chain, const AudioInitializer* end, const AudioStartup& startup, void* engine)
{
    const u32 numGiven = startup.Effects ? startup.Effects->Count : 0;
    std::unique_ptr<Xdk::XAudioEffectRegistration[]> effects(new (std::nothrow) Xdk::XAudioEffectRegistration[numGiven + std::size(LibraryEffects)]);
    if (!effects)
        return ErrorNoMemory;
    u32 count = 0;
    for (; count < numGiven; count++)
        effects[count] = startup.Effects->Effects[count];
    // an effect of the game takes the place of the one here with the same number
    for (const Xdk::XAudioEffectRegistration& effect : LibraryEffects) {
        const auto sameId = [&effect](const Xdk::XAudioEffectRegistration& other) { return other.Id == effect.Id; };
        if (std::none_of(effects.get(), effects.get() + numGiven, sameId))
            effects[count++] = effect;
    }
    std::unique_ptr<EffectTable> table(new (std::nothrow) EffectTable{static_cast<u8>(count), effects.get()});
    if (!table)
        return ErrorNoMemory;
    AudioStartup merged = startup;
    merged.Effects = table.get();
    merged.MaxVoices = std::max<u8>(merged.MaxVoices, 4);
    merged.MaxStages = std::max<u8>(merged.MaxStages, 3);
    do {
        chain++;
    } while (chain < end && !*chain);
    if (chain >= end)
        return ErrorFail;
    const s32 result = (*chain)(chain, end, merged, engine);
    // the sound system reads the list as long as it runs
    if (result >= 0) {
        effects.release();
        table.release();
    }
    return result;
}

// 829405e0
s32 MixTapEffect::QuerySize(const void*, u32& size)
{
    size = sizeof(MixTapEffect);
    return Ok;
}

// 82940680
s32 MixTapEffect::Create(const void* context, void* memory, Xdk::XAudioCustomEffect*& effect)
{
    effect = nullptr;
    if (!memory)
        return ErrorNoMemory;
    const Xdk::XAudioEffect& description = *static_cast<const Xdk::XAudioEffect*>(context);
    effect = new (memory) MixTapEffect(static_cast<Engine*>(const_cast<void*>(description.Context)));
    return Ok;
}

// 82940620
s32 MixTapEffect::GetInfo(u8& maxInstances, u8& flags)
{
    maxInstances = 1;
    flags = 0;
    return Ok;
}

// 82678398
s32 MixTapEffect::GetParameter(u8, Xdk::XAudioParameterType, void*) { return ErrorNotImplemented; }

// 82940640
s32 MixTapEffect::SetParameter(u8 id, Xdk::XAudioParameterType, const void* value)
{
    if (id)
        return ErrorInvalidArgument;
    Owner = *static_cast<Engine* const*>(value);
    return Ok;
}

// 82940668
s32 MixTapEffect::GetContext(void*& context)
{
    context = Owner;
    return Ok;
}

// 829406f8
s32 MixTapEffect::Process(Xdk::XAudioFrame* input, Xdk::XAudioFrame*)
{
    if (!Owner)
        return Ok;
    constexpr u32 FrameSamples = Xdk::XAudioFrame::SamplesPerChannel;
    for (u32 user = 0; user < EngineSettings::MaxLocal; user++) {
        LocalTalker* talker = Owner->Locals[user].get();
        if (!talker || !talker->bUseHeadset) {
            NumFrames[user] = 0;
            continue;
        }
        s16* block = Blocks[user];
        const float* samples = input->Samples + user * FrameSamples;
        for (u32 i = 0; i < FrameSamples; i++) {
            s32 sample = static_cast<s32>(static_cast<double>(talker->Volume * samples[i]) * 32768.);
            if (sample > 0x7fff)
                sample = 0x7fff;
            else if (sample < -0x7fff)
                sample = -0x7fe2; // what the original writes here
            block[NumFrames[user] * FrameSamples + i] = static_cast<s16>(sample);
        }
        if (++NumFrames[user] < FramesPerBlock)
            continue;
        NumFrames[user] = 0;
        const u32 count = talker->Filter.Process(block, block, BlockSamples, Resampler::EMode::DivideBySix);
        talker->PlayToHeadset(reinterpret_cast<const u8*>(block), count * sizeof(s16));
    }
    return Ok;
}
}  // namespace XeVoice
