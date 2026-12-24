// the bink 1 video library (rad game tools, section 82ae7000): the movie, its file reader and its sound tracks.
#pragma once

#include "BinkBackground.h"
#include "Decomp.h"

struct BINK;
using HBINK = BINK*;
struct BINKAUDIODECOMP;

// one plane of a frame: Allocate asks for the buffer, which the caller supplies
struct BINKPLANE
{
    s32 Allocate;     // 0x0
    void* Buffer;     // 0x4
    u32 BufferPitch;  // 0x8
};

struct BINKFRAMEPLANESET
{
    BINKPLANE YPlane;   // 0x0
    BINKPLANE cRPlane;  // 0xc
    BINKPLANE cBPlane;  // 0x18
    BINKPLANE APlane;   // 0x24
};

// the frame buffers the caller owns (BINKNOFRAMEBUFFERS)
struct BINKFRAMEBUFFERS
{
    s32 TotalFrames;              // 0x0
    u32 YABufferWidth;            // 0x4
    u32 YABufferHeight;           // 0x8
    u32 cRcBBufferWidth;          // 0xc
    u32 cRcBBufferHeight;         // 0x10
    u32 FrameNum;                 // 0x14: the frame decoded last
    BINKFRAMEPLANESET Frames[2];  // 0x18
};

// the start of a bink file
struct BINKHDR
{
    u32 Marker;            // 0x0
    u32 Size;              // 0x4
    u32 Frames;            // 0x8
    u32 LargestFrameSize;  // 0xc
    u32 InternalFrames;    // 0x10
    u32 Width;             // 0x14
    u32 Height;            // 0x18
    u32 FrameRate;         // 0x1c
    u32 FrameRateDiv;      // 0x20
    u32 Flags;             // 0x24
    u32 NumTracks;         // 0x28
};

// the file reader
struct BINKIO
{
    u32 (*ReadHeader)(BINKIO* io, s32 offset, void* dest, u32 size);                               // 0x0
    u32 (*ReadFrame)(BINKIO* io, u32 frame, s32 offset, void* dest, u32 size);                     // 0x4
    u32 (*GetBufferSize)(BINKIO* io, u32 size);                                                    // 0x8
    void (*SetInfo)(BINKIO* io, void* buffer, u32 size, u32 fileSize, u32 simulate);               // 0xc
    u32 (*Idle)(BINKIO* io);                                                                       // 0x10
    void (*Close)(BINKIO* io);                                                                     // 0x14
    s32 (*BGControl)(BINKIO* io, u32 control);                                                     // 0x18
    HBINK bink;                                                                                    // 0x1c
    volatile u32 ReadError;                                                                        // 0x20
    volatile u32 DoingARead;                                                                       // 0x24
    volatile u32 BytesRead;                                                                        // 0x28
    volatile u32 Working;                                                                          // 0x2c
    volatile u32 TotalTime;                                                                        // 0x30
    volatile u32 ForegroundTime;                                                                   // 0x34
    volatile u32 IdleTime;                                                                         // 0x38
    volatile u32 ThreadTime;                                                                       // 0x3c
    volatile u32 BufSize;                                                                          // 0x40
    volatile u32 BufHighUsed;                                                                      // 0x44
    volatile u32 CurBufSize;                                                                       // 0x48
    volatile u32 CurBufUsed;                                                                       // 0x4c
    // the state of the reader, FileState in FileReader.cpp
    alignas(8) u8 iodata[0x100];                                                                   // 0x50
    void (*suspend_callback)(BINKIO* io);                                                          // 0xf4
    bool (*try_suspend_callback)(BINKIO* io);                                                      // 0xf8
    void (*resume_callback)(BINKIO* io);                                                           // 0xfc
    void (*idle_on_callback)(BINKIO* io);                                                          // 0x100
    BINKTHREADUSER ThreadUser;                                                                     // 0x104
    u32 ThreadPass;  // 0x148 (BINK + 0x338): the thread pass of the last background read
};

// the xaudio state of a track, see XAudioSound.cpp (offsets from the track)
struct BINKXAUDIO
{
    // the buffer handed to the voice
    struct Packet
    {
        const void* Buffer;  // 0x0
        u32 Size;            // 0x4
        s32 LoopCount;       // 0x8
        u32 LoopStart;       // 0xc
        u32 LoopSize;        // 0x10
        u32 Unused[17];
    };
    void* Voice;              // 0x7c
    Packet Submitted;         // 0x80
    u8* Buffer;               // 0xd8
    u32 BufferSize;           // 0xdc
    u32 ChunkSize;            // 0xe0
    u32 OriginalFrequency;    // 0xe4
    s32 Volume;               // 0xe8
    s32 Pan;                  // 0xec
    u32 Playing;              // 0xf0
    u32 Paused;               // 0xf4
    u32 WritePosition;        // 0xf8
    u32 Filled;               // 0xfc
    u32 MaximumFilled;        // 0x100
    u32 LastPlayPosition;     // 0x104
    u32 FullThreshold;        // 0x108
    u32 LastPlayTime;         // 0x10c
    u32 DropOutTime;          // 0x110
    u32 Silence;              // 0x114
    u32 MixBinsChanged;       // 0x118
    u32 VolumesChanged;       // 0x11c
    u32 MixBinCount;          // 0x120
    u32 VolumeCount;          // 0x124
    u32 MixBins[12];          // 0x128
    u32 VolumeMixBins[12];    // 0x158
    // 0x188: the original writes these behind the track (0x17c bytes), here the track has room for them
    float MixBinVolumes[12];
};

// one playing sound track
struct BINKSND
{
    s32 (*Ready)(BINKSND* sound);                                                       // 0x0
    s32 (*Lock)(BINKSND* sound, u8** address, u32* length);                             // 0x4
    s32 (*Unlock)(BINKSND* sound, u32 filled);                                          // 0x8
    void (*Volume)(BINKSND* sound, s32 volume);                                         // 0xc
    void (*Pan)(BINKSND* sound, s32 pan);                                               // 0x10
    s32 (*Pause)(BINKSND* sound, s32 pause);                                            // 0x14
    s32 (*SetOnOff)(BINKSND* sound, s32 on);                                            // 0x18
    void (*Close)(BINKSND* sound);                                                      // 0x1c
    void (*MixBins)(BINKSND* sound, const u32* bins, u32 count);                        // 0x20
    void (*MixBinVols)(BINKSND* sound, const u32* bins, const s32* volumes, u32 count);  // 0x24
    u32 sndbufsize;             // 0x28
    u8* sndbuf;                 // 0x2c
    u8* sndend;                 // 0x30
    u8* sndwritepos;            // 0x34
    u8* sndreadpos;             // 0x38
    BINKAUDIODECOMP* sndcomp;   // 0x3c
    u32 sndamt;                 // 0x40: shared with the sound thread
    u32 sndconvert8;            // 0x44
    s32 sndendframe;            // 0x48
    u32 sndprime;               // 0x4c
    u32 sndpad;                 // 0x50
    u32 BestSizeIn16;           // 0x54
    u32 BestSizeMask;           // 0x58
    u32 SoundDroppedOut;        // 0x5c
    s32 NoThreadService;        // 0x60
    u32 OnOff;                  // 0x64
    u32 Latency;                // 0x68
    u32 VideoScale;             // 0x6c: 16.16
    u32 freq;                   // 0x70
    s32 bits;                   // 0x74
    s32 chans;                  // 0x78
    BINKXAUDIO snddata;         // 0x7c
};

struct BINK
{
    u32 Width;                        // 0x0
    u32 Height;                       // 0x4
    u32 Frames;                       // 0x8
    u32 FrameNum;                     // 0xc
    u32 LastFrameNum;                 // 0x10
    u32 FrameRate;                    // 0x14
    u32 FrameRateDiv;                 // 0x18
    u32 ReadError;                    // 0x1c
    u32 OpenFlags;                    // 0x20
    u32 BinkType;                     // 0x24
    u32 Size;                         // 0x28
    u32 FrameSize;                    // 0x2c
    u32 SndSize;                      // 0x30
    u32 FrameChangePercent;           // 0x34 up to NumRects: the changed rectangles, not used here
    s32 NumRects;                     // 0xb4
    BINKFRAMEBUFFERS* FrameBuffers;   // 0xb8
    u8* MaskPlane;                    // 0xbc
    u32 MaskPitch;                    // 0xc0
    u32 MaskLength;                   // 0xc4
    u32 LargestFrameSize;             // 0xc8
    u32 InternalFrames;               // 0xcc
    s32 NumTracks;                    // 0xd0
    u32 Highest1SecRate;              // 0xd4
    s32 Highest1SecFrame;             // 0xd8
    s32 Paused;                       // 0xdc
    void* compframe;                  // 0xe4
    u8* preloadptr;                   // 0xe8
    u32* frameoffsets;                // 0xec
    BINKIO bio;                       // 0xf0
    void* ioptr;                      // 0x234
    u32 iosize;                       // 0x238
    u32 decompwidth;                  // 0x23c
    u32 decompheight;                 // 0x240
    s32* trackindexes;                // 0x244
    u32* tracksizes;                  // 0x248
    u32* tracktypes;                  // 0x24c
    s32* trackIDs;                    // 0x250
    u32 playedframes;                 // 0x258
    u32 firstframetime;               // 0x25c
    u32 startframetime;               // 0x260
    u32 startblittime;                // 0x264
    u32 startsynctime;                // 0x268
    u32 startsyncframe;               // 0x26c
    u32 twoframestime;                // 0x270
    u32 slowestframestart;            // 0x274
    u32 slowestframetime;             // 0x278
    u32 slowestframe;                 // 0x27c
    u32 slowest2frametime;            // 0x280
    u32 slowest2frame;                // 0x284
    u32 soundon;                      // 0x288
    u32 videoon;                      // 0x28c
    u32 totalmem;                     // 0x290
    u32 timevdecomp;                  // 0x294
    u32 timeadecomp;                  // 0x298
    u32 timeblit;                     // 0x29c
    u32 timeopen;                     // 0x2a0
    u32 fileframerate;                // 0x2a4
    u32 fileframeratediv;             // 0x2a8
    s32 runtimeframes;                // 0x2ac
    s32 rtindex;                      // 0x2b0
    u32* rtframetimes;                // 0x2b4
    u32* rtadecomptimes;              // 0x2b8
    u32* rtvdecomptimes;              // 0x2bc
    u32* rtblittimes;                 // 0x2c0
    u32* rtreadtimes;                 // 0x2c4
    u32* rtidlereadtimes;             // 0x2c8
    u32* rtthreadreadtimes;           // 0x2cc
    u32 lastdecompframe;              // 0x2d4
    u32 lastresynctime;               // 0x2d8
    u32 doresync;                     // 0x2dc
    u32 decompresult;                 // 0x2e0
    u32 quarterblocks;                // 0x2e4
    u32 playingtracks;                // 0x2e8
    u32 soundskips;                   // 0x2ec
    BINKSND* bsnd;                    // 0x2f0
    u32 keepmaskplane;                // 0x2f4
    u32 skippedlastblit;              // 0x2f8
    u32 skippedblits;                 // 0x2fc
    void* bundles[9];                 // 0x300
    u32 synclag;                      // 0x328
    u32 synclagstep;                  // 0x32c
    u32 pausetime;                    // 0x330
    u32 soundpass;                    // 0x33c
    BINKTHREADUSER soundthread;       // 0x340
    u32 allkeys;                      // 0x380
    BINKFRAMEBUFFERS* ownbuffers;     // 0x384
};

// what the movie did since it was opened
struct BINKSUMMARY
{
    u32 Width;                 // 0x0
    u32 Height;                // 0x4
    u32 TotalTime;             // 0x8
    u32 FileFrameRate;         // 0xc
    u32 FileFrameRateDiv;      // 0x10
    u32 FrameRate;             // 0x14
    u32 FrameRateDiv;          // 0x18
    u32 TotalOpenTime;         // 0x1c
    u32 TotalFrames;           // 0x20
    u32 TotalPlayedFrames;     // 0x24
    u32 SkippedFrames;         // 0x28
    u32 SkippedBlits;          // 0x2c
    u32 SoundSkips;            // 0x30
    u32 TotalBlitTime;         // 0x34
    u32 TotalReadTime;         // 0x38
    u32 TotalVideoDecompTime;  // 0x3c
    u32 TotalAudioDecompTime;  // 0x40
    u32 TotalIdleReadTime;     // 0x44
    u32 TotalBackReadTime;     // 0x48
    u32 TotalReadSpeed;        // 0x4c
    u32 SlowestFrameTime;      // 0x50
    u32 Slowest2FrameTime;     // 0x54
    u32 SlowestFrameNum;       // 0x58
    u32 Slowest2FrameNum;      // 0x5c
    u32 AverageDataRate;       // 0x60
    u32 AverageFrameSize;      // 0x64
    u32 HighestMemAmount;      // 0x68
    u32 TotalIOMemory;         // 0x6c
    u32 HighestIOUsed;         // 0x70
    u32 Highest1SecRate;       // 0x74
    u32 Highest1SecFrame;      // 0x78
};

// the times of the last frames
struct BINKREALTIME
{
    u32 FrameNum;               // 0x0
    u32 FrameRate;              // 0x4
    u32 FrameRateDiv;           // 0x8
    u32 Frames;                 // 0xc
    u32 FramesTime;             // 0x10
    u32 FramesVideoDecompTime;  // 0x14
    u32 FramesAudioDecompTime;  // 0x18
    u32 FramesReadTime;         // 0x1c
    u32 FramesIdleReadTime;     // 0x20
    u32 FramesThreadReadTime;   // 0x24
    u32 FramesBlitTime;         // 0x28
    u32 ReadBufferSize;         // 0x2c
    u32 ReadBufferUsed;         // 0x30
    u32 FramesDataRate;         // 0x34
};

// BinkGetKeyFrame modes
constexpr u32 BINKGETKEYPREVIOUS = 0;
constexpr u32 BINKGETKEYNEXT = 1;
constexpr u32 BINKGETKEYCLOSEST = 2;
constexpr u32 BINKGETKEYNOTEQUAL = 0x80;
// BinkGoto flags
constexpr s32 BINKGOTOQUICK = 1;
constexpr s32 BINKGOTOQUICKSOUND = 2;
// BinkOpen flags
constexpr u32 BINKNOFRAMEBUFFERS = 0x400;
constexpr u32 BINKFRAMERATE = 0x1000;
constexpr u32 BINKPRELOADALL = 0x2000;
constexpr u32 BINKSNDTRACK = 0x4000;
constexpr u32 BINKOLDFRAMEFORMAT = 0x8000;
constexpr u32 BINKRBINVERT = 0x10000;
constexpr u32 BINKGRAYSCALE = 0x20000;
constexpr u32 BINKALPHA = 0x100000;
constexpr u32 BINKNOFILLIOBUF = 0x200000;
constexpr u32 BINKSIMULATE = 0x400000;
constexpr u32 BINKIOSIZE = 0x1000000;
constexpr u32 BINKIOPROCESSOR = 0x2000000;
constexpr u32 BINKFROMMEMORY = 0x4000000;
constexpr u32 BINKNOTHREADEDIO = 0x8000000;
constexpr u32 BINKCOPYSCALEMASK = 0x70000000;
constexpr u32 BINKCOPY2XH = 0x10000000;
constexpr u32 BINKCOPY2XHI = 0x20000000;
constexpr u32 BINKCOPY2XW = 0x30000000;
constexpr u32 BINKCOPY2XWH = 0x40000000;
constexpr u32 BINKCOPY2XWHI = 0x50000000;

using BINKIOOPEN = s32 (*)(BINKIO* io, const char* name, u32 flags);
using BINKSNDOPEN = s32 (*)(BINKSND* sound, u32 freq, s32 bits, s32 chans, u32 flags, HBINK bink);
using BINKSNDSYSOPEN = BINKSNDOPEN (*)(u32 param);

// 82aeaf58: the xaudio sound system BinkSetSoundSystem opens
BINKSNDOPEN BinkOpenXAudio(u32 param);
// 82ae7058
s32 BinkSetSoundSystem(BINKSNDSYSOPEN open, u32 param);
// 82ae7920
HBINK BinkOpen(const char* name, u32 flags);
// 82aea050
void BinkClose(HBINK bink);
// 82ae7808 / 82ae78d0
void BinkGetFrameBuffersInfo(HBINK bink, BINKFRAMEBUFFERS* buffers);
void BinkRegisterFrameBuffers(HBINK bink, BINKFRAMEBUFFERS* buffers);
// 82ae8c30: non zero while the next frame is not due yet
s32 BinkWait(HBINK bink);
// 82ae96e8 / 82ae89a0 / 82ae9c90
// begins the frame BinkDoFrame does next on threads of its own. the result is the frame buffer it goes into, which must not
// be in use from BinkDoFrame on, or -1 when BinkDoFrame does all of it
s32 BinkStartFrame(HBINK bink);
s32 BinkDoFrame(HBINK bink);
s32 BinkShouldSkip(HBINK bink);
void BinkNextFrame(HBINK bink);
// 82ae8e60
s32 BinkPause(HBINK bink, s32 pause);
// 82ae9508
s32 BinkSetSoundOnOff(HBINK bink, s32 on);
// 82ae75a0: the tracks of the next movie opened with BINKSNDTRACK, 8 at most
void BinkSetSoundTrack(u32 count, const u32* tracks);
// 82ae8a78
u32 BinkGetKeyFrame(HBINK bink, u32 frame, u32 flags);
// 82ae9e50
void BinkGoto(HBINK bink, u32 frame, s32 flags);
// 82ae8fe8 / 82ae91c0
void BinkGetSummary(HBINK bink, BINKSUMMARY* summary);
void BinkGetRealtime(HBINK bink, BINKREALTIME* run, u32 frames);
// 82ae93e8 / 82ae9478: a track by its id
void BinkSetVolume(HBINK bink, u32 track, s32 volume);
void BinkSetMixBins(HBINK bink, u32 track, const u32* bins, u32 count);
// 82ae96c8: BGControl of the file reader, -1 without one
s32 BinkControlBackgroundIO(HBINK bink, u32 control);
