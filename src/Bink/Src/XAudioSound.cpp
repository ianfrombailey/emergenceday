#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>

#include "Bink.h"
#include "RadMemory.h"
#include "BinkXdk.h"

using namespace Xdk;

namespace
{
constexpr u32 kSpeakers = 6;
constexpr u32 kMaximumMixBins = 12;

s32 gOpenVoices;  // 82c1f448

// one route from a voice channel to a speaker
struct ChannelMapEntry
{
    u8 InputChannel;   // 0x0
    u8 OutputChannel;  // 0x1
    float Volume;      // 0x4
};

struct ChannelMap
{
    u8 EntryCount;                   // 0x0
    const ChannelMapEntry* Entries;  // 0x4
};

struct VoiceOutputEntry
{
    void* Destination;      // 0x0
    const ChannelMap* Map;  // 0x4
};

struct VoiceOutput
{
    u8 EntryCount;                    // 0x0
    const VoiceOutputEntry* Entries;  // 0x4
};

struct VoiceParameters
{
    u8 Format;       // 0x0: 1 for 16 bit samples, 2 for 8 bit
    u8 Unused3[3];
    u8 Channels;     // 0x4
    u8 Unused4[3];
    u32 SampleRate;  // 0x8
    u32 Unused0[11];
    u8 Unused1[2];
    u8 ChannelMapEntryCount;  // 0x3a
    u8 PacketCount;           // 0x3b
    u32 Unused2[8];
};
static_assert(offsetof(VoiceParameters, SampleRate) == 0x8 && offsetof(VoiceParameters, PacketCount) == 0x3b);

// 82aea1c8: gives the voice the volume, the pitch and the speaker routes of the track
void UpdateVoice(BINKSND* sound)
{
    BINKXAUDIO& data = sound->snddata;
    if (!data.Voice)
        return;
    const s32 volume = std::min(data.Volume, 0x7fff);
    XAudioVoiceSetVolume825e8e00(data.Voice, static_cast<float>(std::pow(static_cast<float>(volume) * (1.0f / 32767.0f), static_cast<double>(5.0f / 3.0f))));
    // the original divides this way around; both rates are the same in practice
    XAudioVoiceSetPitch825e8e78(data.Voice, static_cast<float>(std::log(static_cast<double>(data.OriginalFrequency) / sound->freq) * 1.4426950408889634));
    if (!data.MixBinsChanged && !data.VolumesChanged)
        return;

    // every channel has an entry for every speaker
    ChannelMapEntry entries[kSpeakers * 2];
    for (u32 i = 0; i < kSpeakers * 2; ++i)
        entries[i] = {static_cast<u8>(i / kSpeakers), static_cast<u8>(i % kSpeakers), 0.0f};
    const u32 channelMask = static_cast<u32>(sound->chans - 1);
    if (data.MixBinsChanged)
    {
        data.MixBinsChanged = 0;
        if (data.MixBinCount == 0)
        {
            for (ChannelMapEntry& entry : entries)
                entry.Volume = 1.0f;
        }
        else
        {
            for (u32 i = 0; i < data.MixBinCount; ++i)
                entries[(channelMask & i) * kSpeakers + data.MixBins[i]].Volume = 1.0f;
        }
    }
    if (data.VolumesChanged)
    {
        data.VolumesChanged = 0;
        for (u32 i = 0; i < data.VolumeCount; ++i)
            entries[(channelMask & i) * kSpeakers + data.VolumeMixBins[i]].Volume = data.MixBinVolumes[i];
    }
    const ChannelMap map = {static_cast<u8>(sound->chans * static_cast<s32>(kSpeakers)), entries};
    const VoiceOutputEntry destination = {nullptr, &map};
    const VoiceOutput output = {1, &destination};
    XAudioVoiceSetMix825e8988(data.Voice, &output);
}

// 82aea488: silence in the voice's ring
void FillSilence(BINKXAUDIO& data, u32 position, u32 size)
{
    const u32 first = std::min(size, data.BufferSize - position);
    std::memset(data.Buffer + position, static_cast<u8>(data.Silence), first);
    if (first < size)
        std::memset(data.Buffer, static_cast<u8>(data.Silence), size - first);
}

// 82aea6f8: starts the voice on its ring and waits until it plays
void StartVoice(BINKXAUDIO& data)
{
    u32 position = 0;
    data.Playing = 1;
    XAudioVoice825e8b98(data.Voice);
    data.Submitted.Buffer = data.Buffer;
    data.Submitted.Size = data.BufferSize;
    data.Submitted.LoopCount = -1;
    data.Submitted.LoopStart = 0;
    data.Submitted.LoopSize = data.BufferSize;
    XAudioVoiceSubmit825e8b38(data.Voice, &data.Submitted, 1);
    XAudioVoice825e8da8(data.Voice, 0xffffffff);
    XAudioVoice825e8d50(data.Voice, &position);
    XAudioVoiceStart825e8bf0(data.Voice, 0);
    data.Paused = 0;
    u32 start = BinkTimerRead();
    XAudioVoice825e8cf8(data.Voice, &position);
    bool moving = false;
    u32 first = position;
    do
    {
        position = 0;
        XAudioVoice825e8cf8(data.Voice, &position);
        data.LastPlayPosition = position;
        if (position != first)
        {
            moving = true;
        }
        else if (!moving && BinkTimerRead() - start > 50)
        {
            // started but not moving: starts it again
            XAudioVoiceStart825e8bf0(data.Voice, 0);
            data.Paused = 0;
            start = BinkTimerRead();
            position = 0;
            XAudioVoice825e8cf8(data.Voice, &position);
            first = position;
        }
    } while (data.ChunkSize < data.LastPlayPosition);
    data.LastPlayTime = BinkTimerRead();
}

// 82aea4f0: whether the ring has room for a chunk
s32 Ready(BINKSND* sound)
{
    BINKXAUDIO& data = sound->snddata;
    if (data.Paused || !sound->OnOff)
        return 0;
    if (!data.Playing)
        return 1;
    u32 play = data.LastPlayPosition;
    bool poll = BinkTimerRead() - data.LastPlayTime > 12;
    for (;;)
    {
        bool late = false;
        if (poll)
        {
            // two reads close to each other, or the position is not to be trusted
            u32 before;
            u32 position;
            do
            {
                position = 0;
                before = 0;
                XAudioVoice825e8cf8(data.Voice, &before);
                XAudioVoice825e8cf8(data.Voice, &position);
                XAudioVoice825e8cf8(data.Voice, &position);
            } while (position - before >= 0x400);
            play = position;
            const u32 now = BinkTimerRead();
            late = data.DropOutTime <= now - data.LastPlayTime;
            data.LastPlayPosition = play;
            data.LastPlayTime = now;
        }
        if (!late)
        {
            u32 room = play - data.WritePosition;
            if (play < data.WritePosition)
                room += data.BufferSize;
            room = room < 0x400 ? 0 : (room - 0x400) & ~3u;
            if (room < data.ChunkSize && (data.Filled == 0 || room == 0))
                return 0;
            if (room < data.FullThreshold)
            {
                data.Filled = room;
                return 1;
            }
        }
        // the voice played past the sound: silence at the write position, then another look
        const u32 silence = data.ChunkSize * 2;
        sound->SoundDroppedOut = 1;
        FillSilence(data, data.WritePosition, silence);
        data.WritePosition += silence;
        if (data.BufferSize <= data.WritePosition)
            data.WritePosition -= data.BufferSize;
        poll = true;
    }
}

// 82aea6c0
s32 Lock(BINKSND* sound, u8** address, u32* length)
{
    const BINKXAUDIO& data = sound->snddata;
    *address = data.Buffer + data.WritePosition;
    *length = data.WritePosition + data.Filled <= data.BufferSize ? data.Filled : data.BufferSize - data.WritePosition;
    return 1;
}

// 82aea828
s32 Unlock(BINKSND* sound, u32 filled)
{
    BINKXAUDIO& data = sound->snddata;
    data.WritePosition += filled;
    if (data.BufferSize <= data.WritePosition)
        data.WritePosition -= data.BufferSize;
    data.Filled -= filled;
    if (!data.Playing && data.Filled == 0 && !data.Paused)
        StartVoice(data);
    return 1;
}

// 82aea8a0
void SetVolume(BINKSND* sound, s32 volume)
{
    sound->snddata.Volume = std::min(volume, 0x7fff);
    UpdateVoice(sound);
}

// 82aea8b8
void SetPan(BINKSND* sound, s32 pan)
{
    sound->snddata.Pan = std::min(pan, 0x10000);
    UpdateVoice(sound);
}

// 82aea8d0
void SetMixBins(BINKSND* sound, const u32* bins, u32 count)
{
    BINKXAUDIO& data = sound->snddata;
    count = std::min(count, kMaximumMixBins);
    data.MixBinCount = count;
    data.MixBinsChanged = 1;
    std::memcpy(data.MixBins, bins, count * sizeof(u32));
    UpdateVoice(sound);
}

// 82aea928
void SetMixBinVolumes(BINKSND* sound, const u32* bins, const s32* volumes, u32 count)
{
    BINKXAUDIO& data = sound->snddata;
    count = std::min(count, kMaximumMixBins);
    data.VolumeCount = count;
    data.VolumesChanged = 1;
    std::memcpy(data.VolumeMixBins, bins, count * sizeof(u32));
    for (u32 i = 0; i < count; ++i)
        data.MixBinVolumes[i] = static_cast<float>(std::min(volumes[i], 0x7fff)) * (1.0f / 32767.0f);
    UpdateVoice(sound);
}

// 82aeaac8
s32 SetOnOff(BINKSND* sound, s32 on)
{
    BINKXAUDIO& data = sound->snddata;
    if (on == 0)
    {
        if (sound->OnOff)
        {
            u32 position = 0;
            if (XAudioVoiceStop825e8c38(data.Voice, 1) >= 0)
            {
                u8 running;
                do
                {
                    running = 0;
                    XAudioVoiceIsRunning825e8a38(data.Voice, &running);
                } while (running == 1);
            }
            XAudioVoice825e8d50(data.Voice, &position);
            FillSilence(data, 0, data.BufferSize);
            sound->OnOff = 0;
        }
    }
    else if (!sound->OnOff)
    {
        sound->OnOff = 1;
        data.Playing = 0;
        data.WritePosition = 0;
        data.Filled = data.MaximumFilled;
    }
    return static_cast<s32>(sound->OnOff);
}

// 82aeab88
s32 Pause(BINKSND* sound, s32 pause)
{
    BINKXAUDIO& data = sound->snddata;
    if (pause == 0)
    {
        if (data.Playing)
        {
            data.LastPlayTime = BinkTimerRead();
            XAudioVoiceStart825e8bf0(data.Voice, 0);
        }
        else if (data.Filled == 0)
            StartVoice(data);
        data.Paused = 0;
        return 0;
    }
    if (data.Playing)
        XAudioVoiceStop825e8c38(data.Voice, 1);
    data.Paused = 1;
    return 1;
}

// 82aeac28
void Close(BINKSND* sound)
{
    BINKXAUDIO& data = sound->snddata;
    if (!data.Voice)
        return;
    XAudioVoiceStop825e8c38(data.Voice, 1);
    data.Paused = 1;
    XAudioVoiceDestroy825e88b0(data.Voice);
    data.Voice = nullptr;
    RadFree(data.Buffer);
    --gOpenVoices;
}

// 82aeac98
s32 Open(BINKSND* sound, u32 freq, s32 bits, s32 chans, u32 flags, HBINK bink)
{
    std::memset(sound, 0, sizeof(BINKSND));
    sound->freq = freq;
    sound->bits = bits;
    sound->chans = chans;
    BINKXAUDIO& data = sound->snddata;

    VoiceParameters parameters = {};
    parameters.Format = bits == 16 ? 1 : 2;
    parameters.Channels = static_cast<u8>(chans);
    parameters.SampleRate = freq;
    parameters.ChannelMapEntryCount = kSpeakers * 2;
    parameters.PacketCount = 1;
    if (XAudioVoiceCreate825e9088(&parameters, &data.Voice) < 0)
        return 0;

    const u32 byteRate = static_cast<u32>((bits >> 3) * chans) * freq;
    data.OriginalFrequency = freq;
    data.DropOutTime = 540;
    data.BufferSize = (static_cast<u32>(static_cast<u64>(byteRate) * 600 / 1000) + 0x3ff) & ~0x3ffu;
    data.FullThreshold = static_cast<u32>(static_cast<u64>(data.BufferSize) * 9 / 10);
    data.ChunkSize = (static_cast<u32>(static_cast<u64>(byteRate) * 50 / 1000) + 0xff) & ~0xffu;
    // a short movie fills less than the ring before it starts
    u32 prefill = data.ChunkSize;
    if (bink->FrameRate && bink->FrameRateDiv)
        prefill = static_cast<u32>(static_cast<u64>(bink->Frames) * bink->FrameRateDiv * byteRate / bink->FrameRate);

    data.Buffer = static_cast<u8*>(RadMalloc(data.BufferSize));
    sound->BestSizeIn16 = bits == 8 ? data.ChunkSize << 1 : data.ChunkSize;
    data.Volume = 0x7fff;
    data.Pan = 0x7fff;
    data.Silence = bits == 16 ? 0 : 0x80808080;
    UpdateVoice(sound);
    FillSilence(data, 0, data.BufferSize);
    data.MaximumFilled = std::min(data.BufferSize, prefill);
    data.Filled = data.MaximumFilled;
    sound->OnOff = 1;

    sound->Ready = Ready;
    sound->Lock = Lock;
    sound->Unlock = Unlock;
    sound->Volume = SetVolume;
    sound->Pan = SetPan;
    sound->Pause = Pause;
    sound->SetOnOff = SetOnOff;
    sound->Close = Close;
    sound->MixBins = SetMixBins;
    sound->MixBinVols = SetMixBinVolumes;
    ++gOpenVoices;
    return 1;
}
}  // namespace

BINKSNDOPEN BinkOpenXAudio(u32 param)
{
    return Open;
}
