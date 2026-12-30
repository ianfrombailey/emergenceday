// a sound on a voice, and the memory its wave lies in.
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "UnMemory.h"
#include "UnSoundPieces.h"
#include "UnUserMusic.h"
#include "XeAudioDevice.h"
#include "XeAudioEffects.h"

extern FLOAT GDryVolume, GReverbVolume, GRadioVolume, GCenterVoiceVolume;

namespace {

// the nine channels of a source. the first six are the speakers.
constexpr BYTE NumSourceChannels = 9;

// the head of a cooked wave has the byte order of the console, the format of its streams the one of the file
DWORD ReadBig(const BYTE* data) { return static_cast<DWORD>(data[0]) << 24 | data[1] << 16 | data[2] << 8 | data[3]; }
DWORD ReadLittle(const BYTE* data) { return static_cast<DWORD>(data[3]) << 24 | data[2] << 16 | data[1] << 8 | data[0]; }

struct FVoiceEnd {
    Xdk::XAudioVoice* Voice;
    const FXeSoundBuffer* Buffer;
};
std::vector<FVoiceEnd>& Ends()
{
    static auto& ends = *new std::vector<FVoiceEnd>;
    return ends;
}

void* PhysicalAlloc(INT size)
{
    if (!GMalloc)
        appCreateMalloc();
    return GMalloc->PhysicalAlloc(size, 0);
}

} // namespace

// 824a0c68: the buffer of the wave, made on the first use
FXeSoundBuffer* FXeSoundBuffer::Init(USoundNodeWave* wave, UXeAudioDevice* device)
{
    if (!wave)
        return nullptr;
    if (wave->ResourceID)
        if (FXeSoundBuffer* const* const found = device->WaveBufferMap.Find(wave->ResourceID); found && *found)
            return *found;
    if (wave->FileType != FName(TEXT("XMA")))
        return nullptr;

    FSoundPieces* const pieces = TakeSoundPieces(wave);
    FByteBulkData& cooked = wave->RawData;
    if (!pieces) {
        cooked.MakeSureBulkDataIsLoaded();
        constexpr INT readOnly = 1;
        cooked.LockStatus = readOnly;
    }
    const BYTE* const head = pieces ? pieces->Head : static_cast<const BYTE*>(cooked.BulkData);
    constexpr INT headSize = 12, streamsOffset = 12, streamSize = 20;
    const INT formatSize = ReadBig(head), seekTableSize = ReadBig(head + 4), dataSize = ReadBig(head + 8);

    FXeSoundBuffer* const buffer = new FXeSoundBuffer(device);
    buffer->Format.SampleType = Xdk::XAudioSampleTypeXma;
    buffer->Format.StreamCount = head[headSize + 8];
    Xdk::XAudioPacket packet{};
    for (INT i = 0; i < buffer->Format.StreamCount; i++) {
        const BYTE* const stream = head + headSize + streamsOffset + i * streamSize;
        const BYTE subframes = stream[16];
        buffer->Format.Streams[i] = {ReadLittle(stream + 4), stream[17]};
        packet.Loops[i] = {ReadLittle(stream + 8), ReadLittle(stream + 12), static_cast<u8>(subframes >> 4), static_cast<u8>(subframes & 0xf)};
    }
    packet.Size = dataSize;
    if (pieces && pieces->Streamed) {
        buffer->Pieces = pieces;
        packet.Stream = AsWaveStream(pieces->Streamed);
    } else if (pieces && !(wave->ObjectFlags & RF_RootSet && device->PermanentMemoryFreeSize >= dataSize)) {
        // (played from where they were read to)
        buffer->Pieces = pieces;
        packet.Pieces = pieces->Pieces.GetData();
        packet.PieceSize = FSoundPieces::PieceBytes;
    } else if (!(wave->ObjectFlags & RF_RootSet)) {
        packet.Data = PhysicalAlloc(dataSize);
    } else {
        // the free size goes on below zero when the memory is used up
        packet.Data = device->PermanentMemoryFreeSize < dataSize
            ? PhysicalAlloc(dataSize)
            : device->PermanentMemory + device->PermanentMemoryTotalSize - device->PermanentMemoryFreeSize;
        device->PermanentMemoryFreeSize -= dataSize;
        buffer->bIsPermanent = 1;
    }
    if (!pieces) {
        std::memcpy(packet.Data, head + headSize + formatSize + seekTableSize, dataSize);
        cooked.Unlock();
    } else if (!buffer->Pieces) {
        for (INT i = 0; i < pieces->Pieces.Num(); i++) {
            const INT at = i * FSoundPieces::PieceBytes;
            std::memcpy(static_cast<BYTE*>(packet.Data) + at, pieces->Pieces(i), std::min(dataSize - at, FSoundPieces::PieceBytes));
        }
        delete pieces;
    }
    // (never a second one, and the array would keep room for many)
    buffer->Packets.Empty(1);
    buffer->Packets.AddItem(packet);

    buffer->ResourceID = device->NextResourceID++;
    wave->ResourceID = buffer->ResourceID;
    device->Buffers.AddItem(buffer);
    device->WaveBufferMap.Set(buffer->ResourceID, buffer);
    buffer->ResourceName = wave->GetPathName();
    return buffer;
}

// 824a0a00
FXeSoundBuffer::~FXeSoundBuffer()
{
    if (ResourceID)
        AudioDevice->WaveBufferMap.Remove(ResourceID);
    // the console frees the permanent ones too, they are only let go when the game ends
    if (!bIsPermanent)
        for (INT i = 0; i < Packets.Num(); i++)
            GMalloc->PhysicalFree(Packets(i).Data);
    delete Pieces;
}

INT FXeSoundBuffer::GetSize() const
{
    INT size = 0;
    for (INT i = 0; i < Packets.Num(); i++)
        size += Packets(i).Size;
    return size;
}

// 8249fe90
FXeSoundSource::~FXeSoundSource()
{
    if (Voice)
        Xdk::XAudioReleaseVoice(Voice);
}

void FXeSoundSource::CreateVoice(const FWaveInstance& wave)
{
    Xdk::XAudioChannelMapEntry entries[NumSourceChannels];
    for (BYTE i = 0; i < NumSourceChannels; i++) {
        BYTE input = 0;
        if (NumChannels == 2 && (i == 1 || i == 5))
            input = 1;
        else if (NumChannels == NumMusicChannels && i < NumMusicChannels)
            input = i;
        entries[i] = {input, i, 0.f};
    }
    const Xdk::XAudioVoiceOutput output{GXeAudioEffects.SoundModes[wave.SoundModeVoice]->Voice, NumSourceChannels, entries};
    Xdk::XAudioSourceVoiceInit init{};
    init.Format = Buffer->Format;
    init.bIsMusic = wave.bIsMusic != 0;
    init.MaxOutputCount = 1;
    init.MaxChannelMapEntries = NumSourceChannels;
    init.MaxPacketCount = 2;
    init.MaxPitchRatio = 4.f;
    init.OutputCount = 1;
    init.Outputs = &output;
    Xdk::XAudioVoice* voice = nullptr;
    if (Xdk::XAudioCreateSourceVoice(init, voice) >= 0)
        Voice = voice;
}

// 8249fee8
UBOOL FXeSoundSource::Init(FWaveInstance* wave)
{
    Buffer = FXeSoundBuffer::Init(wave->WaveData, static_cast<UXeAudioDevice*>(AudioDevice));
    if (!Buffer)
        return 0;
    WaveInstance = wave;
    if (Voice)
        Xdk::XAudioReleaseVoice(Voice);
    NumChannels = 0;
    for (INT i = 0; i < Buffer->Format.StreamCount; i++)
        NumChannels += Buffer->Format.Streams[i].ChannelCount;
    bHasReverb = (wave->bUseSpatialization || NumChannels == 1) && !wave->bNoReverb;
    CreateVoice(*wave);

    CurrentPacket = 0;
    if (Buffer->Packets.Num()) {
        Packets[0] = Buffer->Packets(0);
        if (wave->bLoopingSound) {
            Packets[0].LoopCount = Xdk::XAudioLoopForever;
        } else if (wave->bUseSeamlessLooping) {
            Packets[1] = Packets[0];
            Packets[0].Context = 0;
            Packets[1].Context = 1;
            Xdk::XAudioSubmitPacket(Voice, Packets[0]);
            Xdk::XAudioSubmitPacket(Voice, Packets[1]);
        }
        if (wave->bLoopingSound || !wave->bUseSeamlessLooping)
            Xdk::XAudioSubmitPacket(Voice, Packets[0]);
    }
    Update();
    return 1;
}

// 824a0568, and 824a0220 which only calls it
void FXeSoundSource::Update()
{
    if (!WaveInstance || bIsPaused)
        return;
    FWaveInstance& wave = *WaveInstance;
    // a cross fade over a range of no length, heard from exactly its distance, is 0 / 0. not a number would stay in the reverb for good
    if (!(wave.Volume >= 0.f) && !(wave.Volume < 0.f))
        wave.Volume = 0.f;
    // (the radio's volume is made from the same fades: 0 times infinity, or one infinity less another in the difference below)
    if (!(std::fabs(wave.VoiceRadioVolume) <= 1e6f) || !(std::fabs(wave.Volume) <= 1e6f))
        wave.VoiceRadioVolume = wave.Volume = 0.f;
    FLOAT volume = std::clamp(wave.Volume, 0.f, 1.f);

    // half the speed is an octave down and twice the speed one up, straight lines between them
    const FLOAT pitch = std::clamp(wave.Pitch, 0.5f, 2.f);
    Xdk::XAudioSetPitch(Voice, pitch < 1.f ? (pitch - 1.f) * 2.f : pitch - 1.f);

    const FLOAT radio = std::clamp(wave.VoiceRadioVolume - wave.Volume, 0.f, 1.f);
    const FLOAT center = wave.VoiceCenterChannelVolume * 0.5f, centerVoice = center * volume;
    volume = (1.f - center) * volume;

    FLOAT speakers[6] = {volume, volume, volume, volume, volume, volume};
    FLOAT reverb = volume;
    if (NumChannels == 1) {
        // up, right and back from the listener
        FLOAT x = 0.f, y = 0.f, z = 0.f;
        if (wave.bUseSpatialization) {
            const FMatrix& m = static_cast<UXeAudioDevice*>(AudioDevice)->InverseListenerTransform;
            const FVector& p = wave.Location;
            x = m.XPlane.X * p.X + m.YPlane.X * p.Y + m.ZPlane.X * p.Z + m.WPlane.X;
            y = m.XPlane.Y * p.X + m.YPlane.Y * p.Y + m.ZPlane.Y * p.Z + m.WPlane.Y;
            z = m.XPlane.Z * p.X + m.YPlane.Z * p.Y + m.ZPlane.Z * p.Z + m.WPlane.Z;
            constexpr FLOAT smallNumber = 1.e-8f;
            const FLOAT squared = x * x + y * y + z * z;
            const FLOAT scale = squared == 1.f ? 1.f : squared < smallNumber ? 0.f : 1.f / std::sqrt(squared);
            x *= scale;
            y *= scale;
            z *= scale;
        }
        // the sounds have their own falloff, so the distance does not count here
        static constexpr Xdk::X3DCurvePoint volumeCurve[] = {{0.f, 1.f}, {1.f, 1.f}}, reverbCurve[] = {{0.f, 0.5f}, {1.f, 0.5f}};
        const Xdk::X3DListener listener{{0.f, 0.f, 1.f}, {0.f, 1.f, 0.f}, {}, {}};
        const Xdk::X3DEmitter emitter{{0.f, 0.f, 1.f}, {0.f, 1.f, 0.f}, {y, x, -z}, {}, 1, volumeCurve, 2, reverbCurve, 2};
        Xdk::X3DResult result{};
        Xdk::X3DAudioCalculate(listener, emitter, result);
        constexpr INT lowSpeaker = 3;
        for (INT i = 0; i < 6; i++)
            speakers[i] = i == lowSpeaker ? volume * 0.5f : volume * result.Matrix[i];
        reverb = result.ReverbLevel * volume;
    } else if (NumChannels == 2) {
        speakers[2] = speakers[3] = 0.f;
        speakers[4] = speakers[5] = volume * 0.25f;
    }

    Xdk::XAudioEntryVolume volumes[NumSourceChannels];
    for (BYTE i = 0; i < 6; i++)
        volumes[i] = {i, speakers[i] * GDryVolume};
    volumes[6] = {6, bHasReverb ? GReverbVolume * reverb : 0.f};
    volumes[7] = {7, GRadioVolume * radio};
    volumes[8] = {8, GCenterVoiceVolume * centerVoice};
    Xdk::XAudioSetOutputVolumes(Voice, volumes, NumSourceChannels);
    // the dialogue groups are the ones with a share in the center voice
    Xdk::XAudioSetVoiceSpeech(Voice, wave.VoiceCenterChannelVolume > 0.f && !wave.bLoopingSound);
}

// 824a0228
void FXeSoundSource::Play()
{
    if (!WaveInstance)
        return;
    if (!bIsPlaying && NumChannels == NumMusicChannels) {
        GUserMusicControl.NumGameTracks++;
        GUserMusicControl.Update();
    }
    Xdk::XAudioStartVoice(Voice);
    bIsPaused = 0;
    bIsPlaying = 1;
}

// 824a02b8
void FXeSoundSource::Stop()
{
    if (WaveInstance) {
        if (bIsPlaying && NumChannels == NumMusicChannels) {
            GUserMusicControl.NumGameTracks--;
            GUserMusicControl.Update();
        }
        // port: a line that is stopped within its last half second is let play to its end: what stops it counts in frames, which are three
        // times as long here. EDAY_SPEECH_CUTS=1: cut off
        static const bool cuts = std::getenv("EDAY_SPEECH_CUTS") != nullptr;
        constexpr FLOAT mostLeft = 0.5f;
        const FLOAT played = GetPlayedSeconds();
        const FLOAT left = WaveInstance->WaveData ? WaveInstance->WaveData->Duration - played : 0.f;
        const UBOOL bPlaysOn = !cuts && Voice && bIsPlaying && !bIsPaused && played > 0.f && left > 0.02f && left < mostLeft && IsSpeechWave(*WaveInstance)
            && !WaveInstance->bUseSeamlessLooping;
        if (bIsPlaying)
            NoteSpeechEnd(*WaveInstance, played, bPlaysOn);
        if (bPlaysOn) {
            Ends().push_back({Voice, Buffer});
            Voice = nullptr;
        } else {
            Xdk::XAudioStopVoice(Voice);
        }
        bIsPaused = 0;
        bIsPlaying = 0;
        Buffer = nullptr;
    }
    FSoundSource::Stop();
}

void FXeSoundSource::ReleaseEnds(const FXeSoundBuffer* buffer, UBOOL bAll)
{
    std::vector<FVoiceEnd>& ends = Ends();
    for (size_t i = ends.size(); i-- > 0;) {
        u32 state = 0;
        Xdk::XAudioGetVoiceState(ends[i].Voice, state);
        if (bAll || (buffer && ends[i].Buffer == buffer) || state & Xdk::XAudioVoiceStarved) {
            Xdk::XAudioReleaseVoice(ends[i].Voice);
            ends.erase(ends.begin() + static_cast<std::ptrdiff_t>(i));
        }
    }
}

void FXeSoundSource::StopIfPlaying(const FXeSoundBuffer* buffer)
{
    if (WaveInstance && Buffer == buffer)
        Stop();
}

// 824a0358
void FXeSoundSource::Pause()
{
    if (!WaveInstance)
        return;
    Xdk::XAudioStopVoice(Voice);
    bIsPaused = 1;
}

void FXeSoundSource::FinishWave()
{
    if (WaveInstance->bAlreadyNotifiedHook)
        return;
    WaveInstance->bIsFinished = 1;
    WaveInstance->bAlreadyNotifiedHook = 1;
    if (WaveInstance->NotifyBufferFinishedHook && WaveInstance->AudioComponent)
        WaveInstance->NotifyBufferFinishedHook->NotifyWaveInstanceFinished(WaveInstance);
}

// 824a03b8: also gives the next packet to a voice that loops without a gap
UBOOL FXeSoundSource::IsFinished()
{
    if (bIsPaused || !WaveInstance)
        return !bIsPaused;
    u32 state = 0;
    Xdk::XAudioGetVoiceState(Voice, state);
    if (!(state & Xdk::XAudioVoicePlaying) || state & (Xdk::XAudioVoiceStarved | Xdk::XAudioVoiceFlushed)) {
        FinishWave();
        return 1;
    }
    if (WaveInstance->bUseSeamlessLooping && state & Xdk::XAudioVoiceNeedsPacket && !(state & Xdk::XAudioVoicePacketsFull)) {
        FinishWave();
        Xdk::XAudioSubmitPacket(Voice, Packets[CurrentPacket]);
        CurrentPacket = (CurrentPacket + 1) % 2;
    }
    return 0;
}
