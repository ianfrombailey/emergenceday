// the audio device of the console: xma sounds on xaudio's voices.
#pragma once

#include "UnAudio.h"
#include "UnMatrix.h"
#include "XeAudioXdk.h"

class UXeAudioDevice;

// a wave in memory that the decoder reads
class FXeSoundBuffer { // 0x5c bytes
public:
    static FXeSoundBuffer* Init(USoundNodeWave* wave, UXeAudioDevice* device); // 824a0c68

    explicit FXeSoundBuffer(UXeAudioDevice* device) : AudioDevice(device) {}
    FXeSoundBuffer(const FXeSoundBuffer&) = delete;
    FXeSoundBuffer& operator=(const FXeSoundBuffer&) = delete;
    ~FXeSoundBuffer(); // 824a0a00

    INT GetSize() const;

    UXeAudioDevice* AudioDevice;       // 0x00
    Xdk::XAudioSourceFormat Format{};  // 0x04
    TArray<Xdk::XAudioPacket> Packets; // 0x3c
    INT ResourceID = -1;               // 0x48
    FString ResourceName;              // 0x4c
    UBOOL bIsPermanent = 0;            // 0x58
    struct FSoundPieces* Pieces = nullptr; // port: what the packet's pieces belong to
};

class FXeSoundSource final : public FSoundSource { // 0xdc bytes
public:
    explicit FXeSoundSource(UAudioDevice* device) : FSoundSource(device) {}
    ~FXeSoundSource() override; // 8249fe90

    UBOOL Init(FWaveInstance* wave) override;
    void Update() override;
    void Play() override;
    void Stop() override;
    void Pause() override;
    UBOOL IsFinished() override;
    // port: the buffer is about to go
    void StopIfPlaying(const FXeSoundBuffer* buffer);
    FLOAT GetPlayedSeconds() const override { return Voice ? Xdk::XAudioGetPlayedSeconds(Voice) : 0.f; }
    // port: the ends of lines that play on without a source (Stop). those of a buffer end now, and those that are over
    static void ReleaseEnds(const FXeSoundBuffer* buffer, UBOOL bAll = 0);

private:
    static constexpr INT NumMusicChannels = 6; // only music has as many

    void CreateVoice(const FWaveInstance& wave);
    void FinishWave();

    UBOOL bIsPlaying = 0;                // 0x10
    UBOOL bIsPaused = 0;                 // 0x14
    Xdk::XAudioVoice* Voice = nullptr;   // 0x18
    FXeSoundBuffer* Buffer = nullptr;    // 0x1c
    UBOOL bHasReverb = 0;                // 0x20
    INT NumChannels = 0;                 // 0x24
    Xdk::XAudioPacket Packets[2]{};      // 0x28, a seamless loop gives them in turns
    INT CurrentPacket = 0;               // 0xd8
};

class UXeAudioDevice : public UAudioDevice { // 0x180 bytes
public:
    DECLARE_CLASS(UXeAudioDevice, UAudioDevice, UObject, 0x10000004, "XeAudio", "Engine")

    TArray<FXeSoundBuffer*> Buffers;          // 0xec
    TMap<INT, FXeSoundBuffer*> WaveBufferMap; // 0xf8, another kind of map on the console
    FMatrix InverseListenerTransform;         // 0x120
    INT NextResourceID;                       // 0x160
    BYTE* PermanentMemory;                    // 0x164, for the sounds that stay
    INT PermanentMemoryTotalSize;             // 0x168
    INT PermanentMemoryFreeSize;              // 0x16c
    FLOAT LastReverbFade;                     // 0x170
    DOUBLE ReverbFadeStartTime;               // 0x174

    void StaticConstructor(); // 8249efd8
    void FinishDestroy() override;
    UBOOL Exec(const TCHAR* cmd, FOutputDevice& ar) override;
    UBOOL Init() override;
    void Update(UBOOL bRealtime) override;
    void Precache(USoundNodeWave* wave) override { FXeSoundBuffer::Init(wave, this); } // 8249f628
    void FreeResource(USoundNodeWave* wave) override;
    void SetSoundMode(INT mode) override;
    void SetReverb(const FReverbSettings& previous) override;

private:
    void Teardown();              // 8249f068
    FLOAT GetReverbFade() const;  // 8249f438
};

void AutoInitializeRegistrantsXeAudio();
