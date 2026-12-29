// the sound calls of the console: xaudio's voices with their effects, and the math that places a sound. a port puts its own layer here.
#pragma once

#include "Decomp.h"

#include "PortWaveStream.h"

namespace Xdk
{
struct XAudioVoice;

constexpr u32 XAudioMaxStreams = 6;
constexpr u32 XAudioSampleTypePcm8 = 0;
constexpr u32 XAudioSampleTypePcm16 = 1;
constexpr u32 XAudioSampleTypeXma = 4;
constexpr u32 XAudioLoopForever = ~0u;

struct XAudioStreamFormat {
    u32 SampleRate;
    u8 ChannelCount;
};
struct XAudioSourceFormat {
    u32 SampleType;
    u8 StreamCount;
    XAudioStreamFormat Streams[XAudioMaxStreams]; // 0x08
};
struct XAudioLoopRegion {
    u32 Start, End; // the bits where the frames begin
    u8 SubframeEnd, SubframeSkip; // the last quarter of the frame at the end, and the quarters to leave out at the start
};
struct XAudioPacket { // 0x58 bytes
    void* Data;
    u32 Size;
    u32 LoopCount;
    XAudioLoopRegion Loops[XAudioMaxStreams]; // 0x0c
    uintptr_t Context;                        // 0x54
    // port: the data in pieces of PieceSize bytes each, Data is null then
    const u8* const* Pieces;
    u32 PieceSize;
    // port: a wave whose data stays on the disc, Data and Pieces are null then
    port::WaveStream* Stream;
};

// one connection of a voice to the next
struct XAudioChannelMapEntry {
    u8 Input, Output;
    float Volume;
};
struct XAudioVoiceOutput {
    XAudioVoice* Voice; // null is the speakers
    u8 EntryCount;
    const XAudioChannelMapEntry* Entries;
};
struct XAudioEffect {
    u8 Id;
    const void* Context;
};
constexpr u8 XAudioEffectReverb = 3; // the console's own

// what a source voice hands over when it is done with a packet
struct XAudioPacketCallback {
    void* VoiceContext;
    uintptr_t PacketContext;
};

struct XAudioSourceVoiceInit {
    XAudioSourceFormat Format;
    bool bIsMusic;            // 0x38
    u8 MaxOutputCount;        // 0x39
    u8 MaxChannelMapEntries;  // 0x3a
    u8 MaxPacketCount;        // 0x3b
    float MaxPitchRatio;      // 0x3c
    u32 MaxLoopCount;         // 0x40
    u8 OutputCount;           // 0x48
    const XAudioVoiceOutput* Outputs;
    void (*OnPacketDone)(const XAudioPacketCallback& callback); // 0x50
    void* Context;            // 0x58
};
struct XAudioSubmixVoiceInit {
    u8 InputChannelCount;     // 0x01
    u32 SampleRate;           // 0x04, 0 is the one of the mix
    u8 MaxOutputCount;        // 0x08
    u8 MaxChannelMapEntries;  // 0x09
    u8 ProcessingStage;       // 0x0a, voices of a later stage take the output of the earlier ones
    u8 EffectCount;           // 0x0c
    const XAudioEffect* const* Effects;
    u8 OutputCount;           // 0x10
    const XAudioVoiceOutput* Outputs;
    void* Context;            // 0x18
};

enum XAudioVoiceState : u32 {
    XAudioVoicePlaying = 0x01,
    XAudioVoiceStarved = 0x04,
    XAudioVoiceFlushed = 0x10,
    XAudioVoiceNeedsPacket = 0x20,
    XAudioVoicePacketsFull = 0x40,
};

// the volume of a connection, by its place in the channel map
struct XAudioEntryVolume {
    u8 Entry;
    float Volume;
};

enum class XAudioParameterType : u8 { Float = 1, Data = 3 };
struct XAudioParameterData {
    const void* Data;
    u32 Size;
};

// the samples of a frame, one channel after the other
struct XAudioFrame {
    static constexpr u32 SamplesPerChannel = 256;
    u8 ChannelCount; // 0x15
    float* Samples;  // 0x1c
};

// an effect that the game brings along
class XAudioCustomEffect {
public:
    virtual ~XAudioCustomEffect() = default;
    virtual void AddRef() = 0;                                                           // 0x00
    virtual void Release() = 0;                                                          // 0x04
    virtual s32 GetInfo(u8& maxInstances, u8& flags) = 0;                                // 0x08
    virtual s32 GetParameter(u8 id, XAudioParameterType type, void* value) = 0;          // 0x0c
    virtual s32 SetParameter(u8 id, XAudioParameterType type, const void* value) = 0;    // 0x10
    virtual s32 GetContext(void*& context) = 0;                                          // 0x14
    virtual s32 Process(XAudioFrame* input, XAudioFrame* output) = 0;                    // 0x18
};
struct XAudioEffectRegistration {
    u8 Id; // set by the call
    s32 (*QuerySize)(const void* context, u32& size);
    s32 (*Create)(const void* context, void* memory, XAudioCustomEffect*& effect);
};

// the three effects the sound system brings along
s32 XAudioQueryEffectSize0(const void* context, u32& size);                                      // 825eddd0
s32 XAudioCreateEffect0(const void* context, void* memory, XAudioCustomEffect*& effect);          // 825ede30
s32 XAudioQueryEffectSize1(const void* context, u32& size);                                      // 825f1f90
s32 XAudioCreateEffect1(const void* context, void* memory, XAudioCustomEffect*& effect);          // 825f1fd8
s32 XAudioQueryEffectSize2(const void* context, u32& size);                                      // 825ee2d8
s32 XAudioCreateEffect2(const void* context, void* memory, XAudioCustomEffect*& effect);          // 825ee2e8

s32 XAudioRegisterEffects(XAudioEffectRegistration* effects, u32 count); // slot 0x1c of the engine
s32 XAudioUnregisterEffects(const u8* ids, u32 count);                   // slot 0x20 of the engine
void XAudioShutDown();                                                   // 825e9008
s32 XAudioCreateSourceVoice(const XAudioSourceVoiceInit& init, XAudioVoice*& voice); // 825eb138
s32 XAudioCreateSubmixVoice(const XAudioSubmixVoiceInit& init, XAudioVoice*& voice); // 825e90e8
void XAudioAddRefVoice(XAudioVoice* voice);                              // 825e8848
void XAudioReleaseVoice(XAudioVoice* voice);                             // 825e88b0
s32 XAudioSubmitPacket(XAudioVoice* voice, const XAudioPacket& packet);  // slot 0x1c of the packet interface
s32 XAudioStartVoice(XAudioVoice* voice);                                // 825eb660
s32 XAudioStopVoice(XAudioVoice* voice);                                 // slot 0x3c
s32 XAudioDiscontinuity(XAudioVoice* voice);                             // slot 0x38, no packet follows the last one for now
s32 XAudioGetVoiceState(XAudioVoice* voice, u32& state);                 // slot 0x30
s32 XAudioSetPitch(XAudioVoice* voice, float octaves);                   // 825e8e78
s32 XAudioSetVoiceOutputs(XAudioVoice* voice, const XAudioVoiceOutput* outputs, u8 count); // slot 0x24
s32 XAudioSetOutputVolumes(XAudioVoice* voice, const XAudioEntryVolume* volumes, u8 count); // slot 0x28, of the first output
// not of the console: a voice that carries a line of speech is never left out by the mixer's cap on decoded voices
void XAudioSetVoiceSpeech(XAudioVoice* voice, bool isSpeech);
// port: how much of its wave a voice has played
float XAudioGetPlayedSeconds(XAudioVoice* voice);
// port: samples a second of the mix
u32 XAudioGetMixRate();
// port: the voice's effects are set to change nothing, so the mixer need not run them
void XAudioSetEffectsIdle(XAudioVoice* voice, bool isIdle);
s32 XAudioSetEffectParameter(XAudioVoice* voice, u8 effect, u8 id, XAudioParameterType type, const void* value); // 825e8918

struct X3DVector {
    float X, Y, Z;
};
struct X3DCurvePoint {
    float Distance, Setting;
};
struct X3DListener {
    X3DVector OrientFront, OrientTop, Position, Velocity;
};
struct X3DEmitter {
    X3DVector OrientFront, OrientTop, Position, Velocity;
    u32 ChannelCount;
    const X3DCurvePoint* VolumeCurve;
    u32 VolumePointCount;
    const X3DCurvePoint* ReverbCurve;
    u32 ReverbPointCount;
};
struct X3DResult {
    float Matrix[6]; // left, right, center, low, back left, back right
    float ReverbLevel;
};
// 8260f0a8, for six speakers
void X3DAudioCalculate(const X3DListener& listener, const X3DEmitter& emitter, X3DResult& result);

// 828d0190, 828d0268: the music of the player stops, or may play again
void OverrideUserMusic();
void RestoreUserMusic();
}  // namespace Xdk
