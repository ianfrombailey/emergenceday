#include "Bink.h"

#include <algorithm>
#include <cstddef>
#include <cstring>

#include "BinkDecode.h"
#include "BinkXdk.h"
#include "RadMemory.h"

using namespace Xdk;

namespace
{
constexpr u32 kPageWriteCombine = 0x400;
constexpr u32 kMaximumTracks = 8;

char gBinkError[256];  // 82bca148

u32 gForcedFrameRateDiv;          // 82bca140
BINKSNDSYSOPEN gSoundSystemOpen;  // 82c1ba00
BINKSNDOPEN gSoundOpen;           // 82c1ba04
s32 gOpenSounds;                  // 82c1ba08
BINKTHREAD* gIoThread;            // 82c1ba0c
BINKTHREAD* gSoundThread;         // 82c1ba10
u32 gForcedFrameRate = 0xffffffff;  // 82c1ba14
u32 gForcedIoSize = 0xffffffff;     // 82c1ba18
u32 gSimulateRate = 0xffffffff;     // 82c1ba1c
u32 gTrackCount = 1;                // 82c1ba20
s32 gTrackIds[kMaximumTracks];                  // 82c1ba24
BINKIOOPEN gUserOpen;               // 82c1ba44

void SetError(const char* text)
{
    std::strcpy(gBinkError, text);
}

// the movie a thread user is part of
HBINK BinkOfReader(BINKTHREADUSER* user)
{
    return reinterpret_cast<HBINK>(reinterpret_cast<char*>(user) - offsetof(BINK, bio) - offsetof(BINKIO, ThreadUser));
}

HBINK BinkOfSound(BINKTHREADUSER* user)
{
    return reinterpret_cast<HBINK>(reinterpret_cast<char*>(user) - offsetof(BINK, soundthread));
}

// 82ae7000
void* AllocateFor(HBINK bink, u32 size)
{
    bink->totalmem += RadPushedSize() + size;
    return RadPopMalloc(size);
}

// 8 bit buffers take the high byte of each sample
void CopySamples(u8* dest, const u8* source, u32 bytes, bool convert8)
{
    if (!convert8)
    {
        std::memcpy(dest, source, bytes);
        return;
    }
    const s16* samples = reinterpret_cast<const s16*>(source);
    for (u32 i = 0; i < bytes >> 1; ++i)
        dest[i] = static_cast<u8>((samples[i] >> 8) - 0x80);
}

// 82ae7100: moves decoded sound from the ring of every track to its voice
void UpdateSounds(HBINK bink)
{
    if (!bink->bsnd[bink->playingtracks - 1].Ready || !BinkThreadTryLock(gSoundThread, &bink->soundthread))
        return;
    for (u32 i = 0; i < bink->playingtracks; ++i)
    {
        BINKSND& sound = bink->bsnd[i];
        u8* address;
        u32 length;
        while (sound.Ready(&sound) &&
               (sound.BestSizeIn16 < sound.sndamt || (sound.sndendframe < static_cast<s32>(bink->FrameNum) && sound.sndamt != 0)) &&
               sound.Lock(&sound, &address, &length))
        {
            const bool convert8 = sound.sndconvert8 != 0;
            if (convert8)
                length <<= 1;
            length = std::min(length, sound.sndamt);
            if (static_cast<s32>(bink->FrameNum) <= sound.sndendframe)
                length &= sound.BestSizeMask << (sound.sndconvert8 & 0x3f);
            __atomic_fetch_sub(&sound.sndamt, length, __ATOMIC_SEQ_CST);

            const u32 tail = static_cast<u32>(sound.sndend - sound.sndreadpos);
            if (tail < length)
            {
                CopySamples(address, sound.sndreadpos, tail, convert8);
                CopySamples(address + (convert8 ? tail >> 1 : tail), sound.sndbuf, length - tail, convert8);
                sound.sndreadpos = sound.sndbuf + (length - tail);
            }
            else
            {
                CopySamples(address, sound.sndreadpos, length, convert8);
                sound.sndreadpos += length;
            }
            sound.Unlock(&sound, convert8 ? length >> 1 : length);
        }
    }
    BinkThreadUnlock(gSoundThread, &bink->soundthread);
}

// 82ae7470: reads the data of a frame (from 1) and makes it the current one
void ReadFrame(HBINK bink, u32 frame)
{
    if (frame != 0)
        --frame;
    bink->skippedlastblit = 0;
    if (bink->playingtracks)
        UpdateSounds(bink);
    bink->LastFrameNum = bink->FrameNum;
    if (frame == 0)
    {
        // a movie that loops for long gets its sound started over every five minutes
        const u32 now = BinkTimerRead();
        if (bink->lastresynctime == 0)
            bink->lastresynctime = now;
        if (now - bink->lastresynctime > 300000)
        {
            bink->lastresynctime = now;
            bink->doresync = 1;
        }
    }
    const u32* offsets = bink->frameoffsets;
    if (!bink->preloadptr)
    {
        const u32 start = offsets[frame] & ~1u;
        bink->bio.ReadFrame(&bink->bio, frame, static_cast<s32>(start), bink->compframe, (offsets[frame + 1] & ~1u) - start);
    }
    else
    {
        bink->compframe = bink->preloadptr + ((offsets[frame] & ~1u) - (offsets[0] & ~1u));
    }
    if (bink->playingtracks)
        UpdateSounds(bink);
    bink->FrameNum = frame + 1;
}

// 82ae75e8: the most bytes any run of count frames takes, and whether every frame is a key frame
u32 HighestRate(u32 frames, const u32* offsets, u32 count, s32* highestFrame, u32* allKeys)
{
    u32 highest = 0;
    s32 best = 0;
    const s32 last = static_cast<s32>(frames - count);
    for (s32 i = 0; i < last; ++i)
    {
        const u32 size = offsets[count + i] - offsets[i];
        if (highest < size)
        {
            highest = size;
            best = i;
        }
    }
    if (highest == 0)
        highest = static_cast<u32>(static_cast<u64>(offsets[frames] - offsets[0]) * count / frames);

    u32 keys = 1;
    for (s32 i = 0; i < static_cast<s32>(frames); ++i)
    {
        if ((offsets[i] & 1) == 0)
        {
            keys = 0;
            break;
        }
    }
    *allKeys = keys;
    *highestFrame = best;
    return highest;
}

// 82ae76c8: the emptier the read buffer the more urgent
u32 ReaderPriority(BINKTHREADUSER* user, u32 pass)
{
    const BINKIO& io = BinkOfReader(user)->bio;
    if (io.ReadError)
        return 0;
    const u32 percent = (io.CurBufUsed + 1) * 100 / (io.CurBufSize + 1);
    if (percent < 50)
        return ~percent;
    if (io.ThreadPass == pass)
        return 0;
    return 0x80000000u - io.ThreadPass;
}

// 82ae7720
void ReaderWork(BINKTHREADUSER* user, u32 pass)
{
    BINKIO& io = BinkOfReader(user)->bio;
    io.Idle(&io);
    io.ThreadPass = pass;
}

// 82ae7768
void ReaderSuspend(BINKIO* io)
{
    BinkThreadLock(gIoThread, &io->ThreadUser);
}

// 82ae7778
bool ReaderTrySuspend(BINKIO* io)
{
    return BinkThreadTryLock(gIoThread, &io->ThreadUser);
}

// 82ae7788
void ReaderResume(BINKIO* io)
{
    BinkThreadUnlock(gIoThread, &io->ThreadUser);
}

// 82ae7798
void ReaderIdleOn(BINKIO*)
{
    BinkThreadYield();
}

// 82ae77a0
u32 SoundPriority(BINKTHREADUSER* user, u32 pass)
{
    const u32 last = BinkOfSound(user)->soundpass;
    return last == pass ? 0 : ~last;
}

// 82ae77b8
void SoundWork(BINKTHREADUSER* user, u32 pass)
{
    HBINK bink = BinkOfSound(user);
    if (bink->playingtracks)
        UpdateSounds(bink);
    bink->soundpass = pass;
}

// 82ae8bd0: the time from one decode to the next wait
void EndFrameTiming(HBINK bink, u32 now)
{
    if (bink->slowestframestart == 0)
        return;
    const u32 time = now - bink->slowestframestart;
    bink->slowestframestart = 0;
    if (bink->slowestframetime < time)
    {
        bink->slowest2frametime = bink->slowestframetime;
        bink->slowestframetime = time;
        bink->slowest2frame = bink->slowestframe;
        bink->slowestframe = bink->FrameNum;
    }
    else if (bink->slowest2frametime < time)
    {
        bink->slowest2frametime = time;
        bink->slowest2frame = bink->FrameNum;
    }
}

void EndBlitTiming(HBINK bink, u32 now)
{
    if (bink->startblittime == 0)
        return;
    bink->timeblit += now - bink->startblittime;
    bink->startblittime = 0;
}

void RestartClock(HBINK bink, u32 now)
{
    bink->startsynctime = now;
    bink->pausetime = 0;
    bink->startsyncframe = bink->playedframes - 1;
}

// how far into the movie the next frame is due, in milliseconds
u32 NextFrameTime(HBINK bink)
{
    const u64 time = static_cast<u64>(bink->playedframes - bink->startsyncframe) * bink->FrameRateDiv * 1000 / bink->FrameRate;
    return static_cast<u32>(time * bink->bsnd[0].VideoScale >> 16);
}

// the buffers of one plane set, owned by the movie
bool PushPlanes(BINKFRAMEBUFFERS& buffers, BINKFRAMEPLANESET& set)
{
    bool pushed = false;
    const auto push = [&](BINKPLANE& plane, u32 width, u32 height)
    {
        if (!plane.Allocate)
            return;
        RadPushMalloc(&plane.Buffer, width * height);
        plane.BufferPitch = width;
        pushed = true;
    };
    push(set.YPlane, buffers.YABufferWidth, buffers.YABufferHeight);
    push(set.cRPlane, buffers.cRcBBufferWidth, buffers.cRcBBufferHeight);
    push(set.cBPlane, buffers.cRcBBufferWidth, buffers.cRcBBufferHeight);
    push(set.APlane, buffers.YABufferWidth, buffers.YABufferHeight);
    return pushed;
}

bool AllocateFrameBuffers(HBINK bink)
{
    BINKFRAMEBUFFERS buffers;
    BinkGetFrameBuffersInfo(bink, &buffers);
    bool pushed = false;
    for (s32 i = 0; i < buffers.TotalFrames; ++i)
        pushed |= PushPlanes(buffers, buffers.Frames[i]);
    for (s32 i = std::max(buffers.TotalFrames, 0); i < 2; ++i)
    {
        buffers.Frames[i].YPlane.Buffer = nullptr;
        buffers.Frames[i].cRPlane.Buffer = nullptr;
        buffers.Frames[i].cBPlane.Buffer = nullptr;
    }
    if (!pushed)
        return true;
    bink->ownbuffers = static_cast<BINKFRAMEBUFFERS*>(AllocateFor(bink, sizeof(BINKFRAMEBUFFERS)));
    if (!bink->ownbuffers)
        return false;
    bink->FrameBuffers = bink->ownbuffers;
    *bink->ownbuffers = buffers;
    return true;
}

// the buffer between the file and the decoder, or the whole movie
bool AllocateIoBuffers(HBINK bink, u32 flags, u32 simulate)
{
    BINKIO* io = &bink->bio;
    bink->iosize = io->GetBufferSize(io, bink->iosize);
    if (bink->iosize >= static_cast<u32>((static_cast<u64>(bink->Size) * 9) / 10))
    {
        flags |= BINKPRELOADALL;
        bink->OpenFlags |= BINKPRELOADALL;
    }
    if ((flags & BINKPRELOADALL) == 0)
    {
        RadPushMalloc(&bink->compframe, bink->LargestFrameSize);
        bink->ioptr = AllocateFor(bink, bink->iosize);
        if (!bink->ioptr)
            bink->iosize = 0;
        io->SetInfo(io, bink->ioptr, bink->iosize, bink->Size + 8, simulate);
        return true;
    }
    const u32 start = bink->frameoffsets[0] & ~1u;
    const u32 size = bink->Size - start + 8;
    bink->preloadptr = static_cast<u8*>(AllocateFor(bink, size));
    if (!bink->preloadptr)
        return false;
    io->SetInfo(io, nullptr, 0, bink->Size + 8, simulate);
    io->ReadFrame(io, 0, static_cast<s32>(start), bink->preloadptr, size);
    io->Close(io);
    io->ForegroundTime = 0;
    return true;
}

// picks the tracks BinkSetSoundTrack asked for
void SelectTracks(HBINK bink)
{
    bink->playingtracks = 0;
    for (u32 i = 0; bink->NumTracks != 0 && i < gTrackCount; ++i)
    {
        for (s32 track = 0; track < bink->NumTracks; ++track)
        {
            if (bink->trackIDs[track] == gTrackIds[i])
            {
                bink->trackindexes[bink->playingtracks++] = track;
                break;
            }
        }
    }
    gTrackIds[0] = 0;
    gTrackCount = 1;
}

// opens the voice, the ring and the decoder of one playing track
void OpenTrack(HBINK bink, BINKSND& sound, s32 track)
{
    sound.sndbuf = nullptr;
    const u32 type = bink->tracktypes[track];
    if ((type & 0x90000000) == 0 || !gSoundOpen)
        return;
    const s32 chans = (type >> 29 & 1) + 1;
    u32 rate = type & 0xffff;
    if (bink->FrameRate && bink->FrameRateDiv)
    {
        // a movie played at another speed plays its sound at that speed too
        rate = static_cast<u32>((static_cast<double>(rate) * bink->fileframeratediv * bink->FrameRate) /
                                (static_cast<double>(bink->fileframerate) * bink->FrameRateDiv));
    }
    if (!gSoundOpen(&sound, rate, ((type >> 30 & 1) + 1) * 8, chans, bink->OpenFlags, bink))
        return;
    if (sound.BestSizeMask == 0)
        sound.BestSizeMask = 0xffffffff;
    sound.sndbufsize = (bink->tracksizes[track] + 0xff) & ~0xffu;
    sound.sndbuf = static_cast<u8*>(AllocateFor(bink, sound.sndbufsize));
    if (!sound.sndbuf)
    {
        sound.Close(&sound);
        return;
    }
    sound.sndconvert8 = (type >> 27 & 8) == 0;
    sound.sndend = sound.sndbuf + sound.sndbufsize;
    sound.sndwritepos = sound.sndbuf;
    sound.sndreadpos = sound.sndbuf;
    const s32 prime = std::max(static_cast<s32>(750 - sound.Latency), 0);
    sound.sndprime = static_cast<u32>(static_cast<u64>(prime) * chans * rate * 2 / 1000) & ~3u;
    sound.sndprime = std::min(sound.sndprime, sound.sndbufsize);
    const bool dct = (type & 0x80000000) == 0 && (type & 0x10000000) != 0;
    sound.sndcomp = BinkAudioDecompressOpen(type & 0xffff, chans, dct);
    if (!sound.sndcomp)
    {
        sound.Close(&sound);
        sound.sndbuf = nullptr;
    }
    ++gOpenSounds;
    sound.sndendframe = static_cast<s32>(bink->Frames - bink->fileframerate * 3 / (bink->fileframeratediv * 4));
    sound.sndamt = 0;
}

void OpenTracks(HBINK bink)
{
    for (u32 i = 0; i < bink->playingtracks;)
    {
        BINKSND& sound = bink->bsnd[i];
        OpenTrack(bink, sound, bink->trackindexes[i]);
        if (sound.VideoScale == 0)
            sound.VideoScale = 0x10000;
        if (sound.sndbuf)
        {
            ++i;
            continue;
        }
        --bink->playingtracks;
        std::memmove(&bink->trackindexes[i], &bink->trackindexes[i + 1], (bink->playingtracks - i) * sizeof(s32));
    }
}

// the shared thread, started with the first movie that needs it
bool StartThread(BINKTHREAD*& thread, s32 rate)
{
    if (!thread)
    {
        thread = BinkThreadCreate(rate);
        if (thread)
            BinkThreadResume(thread);
    }
    return thread != nullptr;
}
}  // namespace

s32 BinkSetSoundSystem(BINKSNDSYSOPEN open, u32 param)
{
    if (!open)
        return 0;
    // the system stays while a movie plays through it
    if (gSoundSystemOpen && gSoundSystemOpen != open && gOpenSounds != 0)
        return 0;
    gSoundSystemOpen = open;
    if (BINKSNDOPEN sound = open(param))
        gSoundOpen = sound;
    return gSoundOpen != nullptr;
}

void BinkGetFrameBuffersInfo(HBINK bink, BINKFRAMEBUFFERS* buffers)
{
    buffers->FrameNum = 0;
    buffers->YABufferWidth = (bink->decompwidth + 7) & ~7u;
    buffers->YABufferHeight = (bink->decompheight + 7) & ~7u;
    buffers->cRcBBufferWidth = ((bink->decompwidth + 1) / 2 + 7) & ~7u;
    buffers->cRcBBufferHeight = ((bink->decompheight + 1) / 2 + 7) & ~7u;
    BINKFRAMEPLANESET& first = buffers->Frames[0];
    first.YPlane = {1, nullptr, 0};
    first.cRPlane = {1, nullptr, 0};
    first.cBPlane = {1, nullptr, 0};
    first.APlane = {(bink->OpenFlags & BINKALPHA) != 0, nullptr, 0};
    // a movie of key frames never looks at the frame before
    if (bink->allkeys)
    {
        buffers->TotalFrames = 1;
        return;
    }
    buffers->TotalFrames = 2;
    buffers->Frames[1] = first;
}

void BinkRegisterFrameBuffers(HBINK bink, BINKFRAMEBUFFERS* buffers)
{
    if (!bink)
        return;
    bink->FrameBuffers = buffers;
    // the planes are read back while they are decoded, which uncached memory makes slow
    if (buffers && (XQueryMemoryProtect(buffers->Frames[0].YPlane.Buffer) & kPageWriteCombine))
        OutputDebugStringA(
            "\nERROR!! You are passing a write combined memory address to Bink!\nPlayback will be *extremely* slow!  You must pass in read-write\n"
            "cached memory for the Bink texture pointers - see BinkTextures.cpp\nfor an example.\n\n");
}

// 82ae75a0
void BinkSetSoundTrack(u32 count, const u32* tracks)
{
    gTrackCount = std::min(count, kMaximumTracks);
    for (u32 i = 0; i < gTrackCount; ++i)
        gTrackIds[i] = static_cast<s32>(tracks[i]);
}

HBINK BinkOpen(const char* name, u32 flags)
{
    if ((flags & BINKSNDTRACK) == 0)
    {
        gTrackCount = 1;
        gTrackIds[0] = 0;
    }
    BINK info;
    std::memset(&info, 0, sizeof(info));
    info.timeopen = BinkTimerRead();
    gBinkError[0] = '\0';

    const bool fromMemory = (flags & BINKFROMMEMORY) != 0;
    BINKHDR header;
    const auto fail = [&](const char* text) -> HBINK
    {
        SetError(text);
        if (!fromMemory)
            info.bio.Close(&info.bio);
        return nullptr;
    };
    if (fromMemory)
    {
        std::memcpy(&header, name, sizeof(header));
    }
    else
    {
        BINKIOOPEN open = BinkFileOpen;
        if ((flags & BINKIOPROCESSOR) && gUserOpen)
            open = gUserOpen;
        gUserOpen = nullptr;
        if (!open(&info.bio, name, flags))
        {
            if (gBinkError[0] == '\0')
                SetError("Error opening file.");
            return nullptr;
        }
        info.bio.ReadHeader(&info.bio, 0, &header, sizeof(header));
    }

    // BIKf to BIKi
    if (header.Marker < 0x664b4942 || header.Marker > 0x694b4942 || (header.Marker & 0xffffff) != 0x4b4942 || info.bio.ReadError)
        return fail("Not a Bink file.");
    if (header.Frames == 0)
        return fail("The file doesn't contain any compressed frames yet.");

    info.MaskPitch = (header.Width + 15) >> 4;
    info.BinkType = header.Flags;
    info.Width = header.Width;
    info.Height = header.Height;
    info.decompwidth = header.Width;
    info.decompheight = header.Height;
    info.OpenFlags = flags & 0x8fffffff;
    if ((header.Flags & BINKALPHA) == 0)
        info.OpenFlags &= ~BINKALPHA;
    info.OpenFlags |= header.Flags & BINKGRAYSCALE;

    u32 scale = flags & BINKCOPYSCALEMASK;
    if (scale != BINKCOPYSCALEMASK)
    {
        if (scale == 0)
            scale = header.Flags & BINKCOPYSCALEMASK;
        info.OpenFlags |= scale;
        if (scale == BINKCOPY2XW || scale == BINKCOPY2XWH || scale == BINKCOPY2XWHI)
            info.Width = header.Width << 1;
        if (scale == BINKCOPY2XH || scale == BINKCOPY2XHI || scale == BINKCOPY2XWH || scale == BINKCOPY2XWHI)
            info.Height = header.Height << 1;
    }
    if (header.Marker == 0x664b4942 || header.Marker == 0x674b4942)
        info.OpenFlags |= BINKOLDFRAMEFORMAT | BINKRBINVERT;
    else if (header.Marker == 0x684b4942)
        info.OpenFlags |= BINKOLDFRAMEFORMAT;

    info.Frames = header.Frames;
    info.InternalFrames = header.InternalFrames;
    if ((flags & BINKFRAMERATE) && gForcedFrameRate != 0xffffffff)
    {
        info.FrameRate = gForcedFrameRate;
        info.FrameRateDiv = gForcedFrameRateDiv;
        gForcedFrameRate = 0xffffffff;
    }
    else
    {
        info.FrameRate = header.FrameRate;
        info.FrameRateDiv = header.FrameRateDiv;
    }
    info.fileframerate = header.FrameRate;
    info.fileframeratediv = header.FrameRateDiv;
    info.Size = header.Size;
    info.NumTracks = static_cast<s32>(header.NumTracks);
    info.LargestFrameSize = header.LargestFrameSize;
    info.MaskLength = ((info.Height + 15) >> 4) * info.MaskPitch;
    info.quarterblocks = info.MaskLength >> 2;
    info.runtimeframes = static_cast<s32>(((header.FrameRateDiv >> 1) + header.FrameRate) / header.FrameRateDiv);
    if (info.runtimeframes == 0)
        info.runtimeframes = 1;

    RadPushMalloc(info.MaskPlane, info.MaskLength + 16);
    const u32 historySize = static_cast<u32>(info.runtimeframes) * sizeof(u32);
    RadPushMalloc(info.rtframetimes, historySize);
    RadPushMalloc(info.rtadecomptimes, historySize);
    RadPushMalloc(info.rtvdecomptimes, historySize);
    RadPushMalloc(info.rtblittimes, historySize);
    RadPushMalloc(info.rtreadtimes, historySize);
    RadPushMalloc(info.rtidlereadtimes, historySize);
    RadPushMalloc(info.rtthreadreadtimes, historySize);
    // one track at least: its VideoScale is always read
    RadPushMalloc(info.bsnd, std::max(gTrackCount, 1u) * static_cast<u32>(sizeof(BINKSND)));
    RadPushMalloc(info.trackindexes, gTrackCount * sizeof(s32));
    u32 bundleSizes[9];
    BinkBundleSizes(bundleSizes, (info.Width + 15) & ~15u);
    for (u32 i = 0; i < 9; ++i)
        RadPushMalloc(&info.bundles[i], bundleSizes[i]);
    const u32 tracks = header.NumTracks;
    if (!fromMemory)
    {
        RadPushMalloc(info.frameoffsets, (header.InternalFrames + 1) * sizeof(u32));
        RadPushMalloc(info.tracksizes, tracks * sizeof(u32));
        RadPushMalloc(info.tracktypes, tracks * sizeof(u32));
        RadPushMalloc(info.trackIDs, tracks * sizeof(u32));
    }

    HBINK bink = static_cast<HBINK>(AllocateFor(&info, sizeof(BINK)));
    if (!bink)
        return fail("Out of memory.");
    std::memcpy(bink, &info, sizeof(BINK));
    BINKIO* io = &bink->bio;
    io->bink = bink;
    bink->rtadecomptimes[0] = 0;
    bink->rtvdecomptimes[0] = 0;
    bink->rtblittimes[0] = 0;
    bink->rtreadtimes[0] = 0;
    bink->rtidlereadtimes[0] = 0;
    bink->rtthreadreadtimes[0] = 0;

    u8* movie = reinterpret_cast<u8*>(const_cast<char*>(name));
    if (fromMemory)
    {
        bink->tracksizes = reinterpret_cast<u32*>(movie + sizeof(BINKHDR));
        bink->tracktypes = bink->tracksizes + tracks;
        bink->trackIDs = reinterpret_cast<s32*>(bink->tracktypes + tracks);
        bink->frameoffsets = reinterpret_cast<u32*>(bink->trackIDs + tracks);
    }
    else
    {
        io->ReadHeader(io, -1, bink->tracksizes, tracks * sizeof(u32));
        io->ReadHeader(io, -1, bink->tracktypes, tracks * sizeof(u32));
        io->ReadHeader(io, -1, bink->trackIDs, tracks * sizeof(u32));
        io->ReadHeader(io, -1, bink->frameoffsets, (bink->InternalFrames + 1) * sizeof(u32));
        if (io->ReadError)
            return fail("Error reading Bink header.");
    }
    bink->Highest1SecRate = HighestRate(bink->Frames, bink->frameoffsets, static_cast<u32>(bink->runtimeframes), &bink->Highest1SecFrame, &bink->allkeys);

    if ((flags & BINKNOFRAMEBUFFERS) == 0 && !AllocateFrameBuffers(bink))
    {
        RadFree(bink);
        return fail("Out of memory.");
    }
    bink->iosize = bink->Highest1SecRate;
    if ((flags & BINKIOSIZE) && gForcedIoSize != 0xffffffff)
    {
        bink->iosize = gForcedIoSize;
        gForcedIoSize = 0xffffffff;
    }
    u32 simulate = 0;
    if ((flags & BINKSIMULATE) && gSimulateRate != 0xffffffff)
    {
        simulate = gSimulateRate;
        gSimulateRate = 0xffffffff;
    }
    if (fromMemory)
    {
        bink->preloadptr = movie + (bink->frameoffsets[0] & ~1u);
    }
    else if (!AllocateIoBuffers(bink, flags, simulate))
    {
        RadFree(bink->FrameBuffers);
        RadFree(bink);
        return fail("Out of memory.");
    }

    bink->MaskPlane[bink->MaskLength] = 0;
    bink->FrameNum = 0xffffffff;
    bink->twoframestime = bink->FrameRate ? static_cast<u32>(static_cast<u64>(bink->FrameRateDiv) * 2000 / bink->FrameRate) : 2000;
    bink->videoon = 1;
    ReadFrame(bink, 1);
    bink->timeopen = BinkTimerRead() - bink->timeopen;
    bink->bsnd[0].VideoScale = 0x10000;
    SelectTracks(bink);
    OpenTracks(bink);

    if (bink->playingtracks)
    {
        bink->soundon = 1;
        if (!bink->bsnd[0].NoThreadService && StartThread(gSoundThread, -13))
            BinkThreadAddUser(gSoundThread, &bink->soundthread, SoundPriority, SoundWork);
    }
    if ((bink->OpenFlags & BINKNOTHREADEDIO) == 0 && !bink->preloadptr && StartThread(gIoThread, 60))
        BinkThreadAddUser(gIoThread, &io->ThreadUser, ReaderPriority, ReaderWork);
    io->resume_callback = ReaderResume;
    io->suspend_callback = ReaderSuspend;
    io->try_suspend_callback = ReaderTrySuspend;
    io->idle_on_callback = ReaderIdleOn;
    if (!bink->preloadptr && (flags & BINKNOFILLIOBUF) == 0)
    {
        while (io->Idle(io))
        {
        }
    }
    return bink;
}

s32 BinkShouldSkip(HBINK bink)
{
    if (bink->Paused || bink->FrameNum >= bink->Frames || !bink->playingtracks || !bink->soundon)
        return 0;
    const u32 due = NextFrameTime(bink);
    const u32 time = BinkTimerRead() - bink->synclag - bink->startsynctime;
    return due <= time && bink->twoframestime < time - due;
}

s32 BinkWait(HBINK bink)
{
    if (!bink || (bink->playedframes == 0 && !bink->Paused) || bink->ReadError)
        return 0;
    if (bink->startsynctime == 0)
        RestartClock(bink, BinkTimerRead());
    const u32 start = bink->startsynctime;
    if (bink->playingtracks)
        UpdateSounds(bink);
    const u32 now = BinkTimerRead();
    EndBlitTiming(bink, now);
    EndFrameTiming(bink, now);

    if (!bink->Paused && (!bink->playingtracks || bink->soundon))
    {
        if (bink->FrameRate == 0)
            return 0;
        u32 lag = bink->synclag;
        const s32 time = static_cast<s32>(now - lag - start);
        const s32 due = static_cast<s32>(NextFrameTime(bink));
        if (due <= time)
        {
            const s32 late = time - due;
            if (static_cast<s32>(bink->twoframestime) < late)
            {
                if (!bink->playingtracks)
                {
                    RestartClock(bink, now);
                }
                else
                {
                    // the picture catches up with the sound a frame's time per frame
                    bink->synclag = static_cast<u32>(late);
                    bink->synclagstep = static_cast<u32>(static_cast<u64>(static_cast<u32>(late)) * bink->FrameRateDiv / bink->FrameRate);
                    lag = static_cast<u32>(late);
                }
            }
            bink->synclag = bink->synclagstep <= lag ? lag - bink->synclagstep : 0;
            return 0;
        }
    }
    if (!bink->preloadptr)
    {
        BINKIO& io = bink->bio;
        if ((bink->OpenFlags & BINKNOTHREADEDIO) == 0 && std::min(bink->Highest1SecRate, u32{io.CurBufSize}) >> 1 <= io.CurBufUsed)
            return 1;
        if (BinkThreadTryLock(gIoThread, &io.ThreadUser))
        {
            io.Idle(&io);
            BinkThreadUnlock(gIoThread, &io.ThreadUser);
        }
    }
    return 1;
}

s32 BinkPause(HBINK bink, s32 pause)
{
    if (!bink)
        return 0;
    const u32 now = BinkTimerRead();
    EndBlitTiming(bink, now);
    EndFrameTiming(bink, now);
    const bool resumed = pause == 0 && bink->Paused != 0;
    if (pause != 0 && bink->Paused == 0)
        bink->pausetime = bink->startsynctime ? now - bink->startsynctime : 0;
    bink->Paused = pause;
    BinkThreadLock(gSoundThread, &bink->soundthread);
    for (u32 i = 0; i < bink->playingtracks; ++i)
        bink->bsnd[i].Pause(&bink->bsnd[i], pause);
    BinkThreadUnlock(gSoundThread, &bink->soundthread);
    if (bink->playedframes && bink->playingtracks)
        UpdateSounds(bink);
    if (resumed)
        bink->startsynctime = BinkTimerRead() - bink->pausetime;
    return bink->Paused;
}

// 82ae8a78: the key frame at or near a frame, 0 when there is none
u32 BinkGetKeyFrame(HBINK bink, u32 frame, u32 flags)
{
    if (!bink)
        return 0;
    const auto isKey = [bink](u32 index) { return (bink->frameoffsets[index] & 1) != 0; };
    if ((flags & BINKGETKEYNOTEQUAL) == 0 && isKey(frame - 1))
        return frame;
    s32 before = static_cast<s32>(frame) - 2;
    u32 after = frame;
    switch (flags & 0x7f)
    {
    case BINKGETKEYPREVIOUS:
        while (before >= 1 && !isKey(static_cast<u32>(before)))
            --before;
        return static_cast<u32>(before + 1);
    case BINKGETKEYNEXT:
        while (after < bink->Frames)
        {
            if (isKey(after++))
                return after;
        }
        return 0;
    case BINKGETKEYCLOSEST:
        for (;; --before)
        {
            if (before >= 0 && isKey(static_cast<u32>(before)))
                return static_cast<u32>(before + 1);
            if (after < bink->Frames)
            {
                if (isKey(after++))
                    return after;
            }
            else if (before < 0)
            {
                return 0;
            }
        }
    default:
        return 0;
    }
}

// 82ae8fe8: what the movie did since it was opened
void BinkGetSummary(HBINK bink, BINKSUMMARY* summary)
{
    if (!bink || !summary)
        return;
    const u32 now = BinkTimerRead();
    EndBlitTiming(bink, now);
    EndFrameTiming(bink, now);
    const BINKIO& io = bink->bio;
    std::memset(summary, 0, sizeof(*summary));
    summary->FrameRate = bink->FrameRate;
    summary->FrameRateDiv = bink->FrameRateDiv;
    summary->SkippedBlits = bink->skippedblits;
    summary->SoundSkips = bink->soundskips;
    summary->FileFrameRate = bink->fileframerate;
    summary->FileFrameRateDiv = bink->fileframeratediv;
    summary->TotalFrames = bink->Frames;
    summary->TotalPlayedFrames = bink->playedframes;
    summary->TotalTime = BinkTimerRead() - bink->firstframetime;
    summary->TotalOpenTime = bink->timeopen;
    summary->TotalAudioDecompTime = bink->timeadecomp;
    summary->TotalVideoDecompTime = bink->timevdecomp;
    summary->TotalBlitTime = bink->timeblit;
    summary->HighestMemAmount += bink->totalmem;
    summary->TotalReadSpeed = static_cast<u32>(static_cast<u64>(io.BytesRead) * 1000 / (static_cast<u64>(io.TotalTime) + 1));
    summary->TotalReadTime = io.ForegroundTime;
    summary->TotalIdleReadTime = io.IdleTime;
    summary->TotalBackReadTime = io.ThreadTime;
    const u32 bytes = bink->Size - (bink->frameoffsets[0] & ~1u);
    summary->AverageDataRate = static_cast<u32>(static_cast<u64>(bink->fileframerate) * bytes / (static_cast<u64>(bink->Frames) * bink->fileframeratediv));
    summary->AverageFrameSize = bytes / bink->Frames;
    summary->Highest1SecRate = bink->Highest1SecRate;
    summary->Highest1SecFrame = static_cast<u32>(bink->Highest1SecFrame + 1);
    summary->Width = bink->Width;
    summary->Height = bink->Height;
    summary->SlowestFrameTime = bink->slowestframetime;
    summary->Slowest2FrameTime = bink->slowest2frametime;
    summary->SlowestFrameNum = bink->slowestframe;
    summary->Slowest2FrameNum = bink->slowest2frame;
    summary->TotalIOMemory = io.BufSize;
    summary->HighestIOUsed = io.BufHighUsed;
}

// 82ae91c0: the times of the last frames, a second of them at most (0 for all of it)
void BinkGetRealtime(HBINK bink, BINKREALTIME* run, u32 frames)
{
    const u32 now = BinkTimerRead();
    EndBlitTiming(bink, now);
    EndFrameTiming(bink, now);
    if (frames == 0 || frames >= static_cast<u32>(bink->runtimeframes))
        frames = static_cast<u32>(bink->runtimeframes) - 1;
    if (frames > bink->FrameNum)
        frames = bink->FrameNum - 1;
    if (frames == 0)
        frames = 1;
    run->FrameNum = bink->LastFrameNum;
    run->FrameRate = bink->FrameRate;
    run->FrameRateDiv = bink->FrameRateDiv;
    run->ReadBufferSize = bink->bio.CurBufSize;
    run->ReadBufferUsed = bink->bio.CurBufUsed;
    const u32 bytes = bink->frameoffsets[bink->FrameNum] - bink->frameoffsets[bink->FrameNum - frames];
    run->FramesDataRate = static_cast<u32>(static_cast<u64>(bytes) * bink->fileframerate / (static_cast<u64>(bink->fileframeratediv) * frames));

    const u32 newest = static_cast<u32>(bink->rtindex);
    u32 oldest = newest + frames;
    if (oldest >= static_cast<u32>(bink->runtimeframes))
        oldest -= static_cast<u32>(bink->runtimeframes);
    run->Frames = frames;
    run->FramesTime = bink->rtframetimes[newest] - bink->rtframetimes[oldest];
    if (run->FramesTime == 0)
        run->FramesTime = 1;
    run->FramesVideoDecompTime = bink->rtvdecomptimes[newest] - bink->rtvdecomptimes[oldest];
    run->FramesAudioDecompTime = bink->rtadecomptimes[newest] - bink->rtadecomptimes[oldest];
    run->FramesBlitTime = bink->rtblittimes[newest] - bink->rtblittimes[oldest];
    run->FramesReadTime = bink->rtreadtimes[newest] - bink->rtreadtimes[oldest];
    run->FramesIdleReadTime = bink->rtidlereadtimes[newest] - bink->rtidlereadtimes[oldest];
    run->FramesThreadReadTime = bink->rtthreadreadtimes[newest] - bink->rtthreadreadtimes[oldest];
}

namespace
{
// the playing track with an id
BINKSND* FindTrack(HBINK bink, u32 id)
{
    if (!bink)
        return nullptr;
    for (s32 i = 0; i < static_cast<s32>(bink->playingtracks); ++i)
    {
        if (bink->trackIDs[bink->trackindexes[i]] == static_cast<s32>(id))
            return &bink->bsnd[i];
    }
    return nullptr;
}
}  // namespace

// 82ae93e8
void BinkSetVolume(HBINK bink, u32 track, s32 volume)
{
    BINKSND* sound = FindTrack(bink, track);
    if (sound && sound->Volume)
        sound->Volume(sound, volume);
}

// 82ae9478
void BinkSetMixBins(HBINK bink, u32 track, const u32* bins, u32 count)
{
    BINKSND* sound = FindTrack(bink, track);
    if (sound && sound->MixBins)
        sound->MixBins(sound, bins, count);
}

// 82ae96c8
s32 BinkControlBackgroundIO(HBINK bink, u32 control)
{
    return bink->bio.BGControl ? bink->bio.BGControl(&bink->bio, control) : -1;
}

s32 BinkSetSoundOnOff(HBINK bink, s32 on)
{
    if (!bink)
        return 0;
    s32 result = 0;
    bool locked = false;
    for (u32 i = 0; i < bink->playingtracks; ++i)
    {
        BINKSND& sound = bink->bsnd[i];
        if (!sound.SetOnOff)
            continue;
        if (!locked)
        {
            locked = true;
            BinkThreadLock(gSoundThread, &bink->soundthread);
        }
        if (sound.SetOnOff(&sound, on != 0))
        {
            result = 1;
            if (!bink->soundon)
            {
                bink->soundon = 1;
                bink->startsynctime = 0;
                bink->synclag = 0;
                bink->pausetime = 0;
            }
        }
        else if (bink->soundon)
        {
            sound.sndwritepos = sound.sndbuf;
            sound.sndreadpos = sound.sndbuf;
            sound.sndamt = 0;
            if ((bink->FrameNum != 1 || bink->lastdecompframe == 1) && sound.sndprime != 0)
            {
                // silence in front of the next sound, for the time the voice needs to fill
                const u32 bytes = sound.sndprime;
                const u32 room = static_cast<u32>(sound.sndreadpos - sound.sndbuf);
                if (room < bytes)
                {
                    std::memset(sound.sndbuf, 0, room);
                    sound.sndreadpos += sound.sndbufsize - bytes;
                    std::memset(sound.sndreadpos, 0, bytes - room);
                }
                else
                {
                    sound.sndreadpos -= bytes;
                    std::memset(sound.sndreadpos, 0, bytes);
                }
                __atomic_fetch_add(&sound.sndamt, bytes, __ATOMIC_SEQ_CST);
            }
            bink->soundon = 0;
        }
    }
    if (locked)
        BinkThreadUnlock(gSoundThread, &bink->soundthread);
    return result;
}

namespace
{
// puts the sound of the frame into the ring of one track
void DecodeTrack(BINKSND& sound, const u8* data, u32 bytes)
{
    while (bytes != 0)
    {
        u8* samples;
        u32 length;
        const u32 room = sound.sndbufsize - sound.sndamt;
        BinkAudioDecompress(sound.sndcomp, &samples, &length, data, &data);
        length = std::min(length, bytes);
        bytes -= length;
        if (room < length)
        {
            // drops the oldest sound
            const u32 drop = length - room;
            sound.sndreadpos += drop;
            __atomic_fetch_sub(&sound.sndamt, drop, __ATOMIC_SEQ_CST);
            if (sound.sndend < sound.sndreadpos)
                sound.sndreadpos -= sound.sndbufsize;
        }
        __atomic_fetch_add(&sound.sndamt, length, __ATOMIC_SEQ_CST);
        const u32 tail = static_cast<u32>(sound.sndend - sound.sndwritepos);
        if (tail < length)
        {
            std::memcpy(sound.sndwritepos, samples, tail);
            std::memcpy(sound.sndbuf, samples + tail, length - tail);
            sound.sndwritepos = sound.sndbuf + (length - tail);
        }
        else
        {
            std::memcpy(sound.sndwritepos, samples, length);
            sound.sndwritepos += length;
        }
    }
}
}  // namespace

s32 BinkStartFrame(HBINK bink)
{
    if (!bink || bink->lastdecompframe == bink->FrameNum || !bink->videoon || !bink->FrameBuffers || bink->FrameNum == 0 || bink->ReadError)
        return -1;
    // the picture's bits behind the sound tracks' (as BinkDoFrame walks them)
    const u8* frame = static_cast<const u8*>(bink->compframe);
    const u8* data = frame;
    for (s32 track = 0; track < bink->NumTracks; ++track)
    {
        u32 size;
        std::memcpy(&size, data, sizeof(size));
        data += sizeof(size) + size;
    }
    const u32 index = bink->FrameNum - 1;
    const u32 bytes = (bink->frameoffsets[index + 1] & ~1u) - (bink->frameoffsets[index] & ~1u);
    const u32 used = static_cast<u32>(data - frame);
    if (used >= bytes)
        return -1;
    return BinkPipeStart(bink, bink->FrameBuffers, bink->FrameNum, bink->Frames, data, bytes - used, bink->frameoffsets[index] & 1, bink->OpenFlags, bink->BinkType, bink->MaskPitch,
                         bink->MaskLength, bink->LargestFrameSize);
}

s32 BinkDoFrame(HBINK bink)
{
    if (!bink || bink->lastdecompframe == bink->FrameNum)
        return 0;
    BINKIO& io = bink->bio;
    if (bink->doresync)
    {
        bink->doresync = 0;
        if (bink->soundon)
        {
            BinkSetSoundOnOff(bink, 0);
            BinkSetSoundOnOff(bink, 1);
        }
        bink->startsynctime = 0;
        bink->pausetime = 0;
        bink->synclag = 0;
    }
    if (bink->Paused)
    {
        bink->startsynctime = 0;
        bink->pausetime = 0;
        bink->synclag = 0;
    }
    bink->skippedlastblit = 0;
    io.Working = 1;

    // the times of the last second, newest first
    bink->startframetime = BinkTimerRead();
    const s32 previous = bink->rtindex;
    if (--bink->rtindex < 0)
        bink->rtindex = bink->runtimeframes - 1;
    const s32 index = bink->rtindex;
    bink->rtframetimes[index] = bink->startframetime;
    bink->rtvdecomptimes[index] = bink->timevdecomp;
    bink->rtadecomptimes[index] = bink->timeadecomp;
    bink->rtblittimes[index] = bink->timeblit;
    bink->rtreadtimes[index] = io.ForegroundTime;
    bink->rtidlereadtimes[index] = io.IdleTime;
    bink->rtthreadreadtimes[index] = io.ThreadTime;
    if (bink->firstframetime == 0)
    {
        bink->rtframetimes[previous] = bink->startframetime - static_cast<u32>(static_cast<u64>(bink->fileframeratediv) * 1000 / bink->fileframerate);
        io.ThreadTime = 0;
        io.IdleTime = 0;
        bink->firstframetime = bink->startframetime;
    }
    else if (bink->playingtracks)
    {
        UpdateSounds(bink);
    }
    bink->slowestframestart = bink->startframetime;
    if (io.ReadError)
        bink->ReadError = 1;
    if (bink->ReadError)
        return 1;

    // each track: the size of its data, then the decoded size and the packets
    const u8* data = static_cast<const u8*>(bink->compframe);
    bool locked = false;
    for (s32 track = 0; track < bink->NumTracks; ++track)
    {
        u32 size;
        std::memcpy(&size, data, sizeof(size));
        data += sizeof(size);
        const s32* end = bink->trackindexes + bink->playingtracks;
        const s32* playing = std::find(bink->trackindexes, const_cast<s32*>(end), track);
        if (playing != end && size != 0)
        {
            u32 bytes;
            std::memcpy(&bytes, data, sizeof(bytes));
            if (!locked)
            {
                locked = true;
                BinkThreadLock(gSoundThread, &bink->soundthread);
            }
            DecodeTrack(bink->bsnd[playing - bink->trackindexes], data + sizeof(bytes), bytes);
        }
        data += size;
    }
    if (locked)
        BinkThreadUnlock(gSoundThread, &bink->soundthread);
    const u32 soundDone = BinkTimerRead();

    if (bink->videoon && bink->FrameBuffers)
    {
        if (!bink->keepmaskplane)
            std::memset(bink->MaskPlane, 0, bink->MaskLength);
        if (!bink->preloadptr && !io.DoingARead && io.CurBufUsed < std::min(bink->Highest1SecRate, u32{io.CurBufSize}) * 3 >> 2)
        {
            if (BinkThreadTryLock(gIoThread, &io.ThreadUser))
            {
                io.Idle(&io);
                BinkThreadUnlock(gIoThread, &io.ThreadUser);
            }
            else if ((bink->OpenFlags & BINKNOTHREADEDIO) == 0)
            {
                BinkThreadYield();
            }
        }
        // a frame BinkStartFrame started is built by the pipeline's threads
        if (BinkPipeFinish(bink, bink->FrameBuffers, bink->FrameNum, bink->Frames))
            bink->decompresult = 0;
        else
        {
            BinkPipeDrain(bink);
            bink->decompresult = BinkDecompressPlanes(bink->FrameBuffers, bink->MaskPlane, bink->MaskPitch, data, bink->frameoffsets[bink->FrameNum - 1] & 1, bink->bundles, bink->OpenFlags, bink->BinkType);
        }
    }
    if (bink->playingtracks)
        UpdateSounds(bink);
    bink->NumRects = -1;
    ++bink->playedframes;
    if (bink->startsynctime == 0)
        RestartClock(bink, BinkTimerRead());
    const u32 now = BinkTimerRead();
    io.Working = 0;
    bink->startblittime = now;
    bink->lastdecompframe = bink->FrameNum;
    bink->timeadecomp += soundDone - bink->startframetime;
    bink->LastFrameNum = bink->FrameNum;
    bink->timevdecomp += now - soundDone;
    return 0;
}

void BinkNextFrame(HBINK bink)
{
    if (!bink)
        return;
    BINKIO& io = bink->bio;
    bink->skippedlastblit = 0;
    io.Working = 0;
    bool restart = false;
    for (u32 i = 0; i < bink->playingtracks; ++i)
    {
        BINKSND& sound = bink->bsnd[i];
        if (!sound.SoundDroppedOut)
            continue;
        sound.SoundDroppedOut = 0;
        if (bink->FrameNum > 1 && static_cast<s32>(bink->FrameNum) <= sound.sndendframe)
            restart = true;
    }
    if (restart)
    {
        // the sound ran dry: fills the read buffer, then starts sound and picture over together
        ++bink->soundskips;
        BinkThreadLockBoth(gSoundThread, &bink->soundthread, gIoThread, &io.ThreadUser);
        BinkSetSoundOnOff(bink, 0);
        while (io.CurBufUsed < static_cast<u32>(static_cast<u64>(io.CurBufSize) * 29 >> 5) && io.Idle(&io))
        {
        }
        bink->startsynctime = 0;
        bink->synclag = 0;
        bink->pausetime = 0;
        BinkSetSoundOnOff(bink, 1);
        BinkThreadUnlock(gSoundThread, &bink->soundthread);
        BinkThreadUnlock(gIoThread, &io.ThreadUser);
    }
    io.Working = 1;
    if (bink->playingtracks)
        UpdateSounds(bink);
    EndBlitTiming(bink, BinkTimerRead());
    ReadFrame(bink, bink->FrameNum < bink->Frames ? bink->FrameNum + 1 : 1);
    io.Working = 0;
}

// 82ae9e50: decodes up to a frame, from the key frame before it and with a second of sound in front of it
void BinkGoto(HBINK bink, u32 frame, s32 flags)
{
    if (!bink)
        return;
    BINKIO& io = bink->bio;
    frame = std::min(std::max(frame, 1u), bink->Frames);
    io.Working = 1;
    u32 start = frame;
    if ((flags & BINKGOTOQUICKSOUND) == 0 && bink->playingtracks)
    {
        const u32 second = (bink->FrameRate + bink->FrameRateDiv - 1) / bink->FrameRateDiv;
        start = second < frame ? frame - second : 1;
    }
    const u32 current = bink->FrameNum;
    if (current == frame)
    {
        io.Working = 0;
        return;
    }
    u32 key = frame;
    if ((flags & BINKGOTOQUICK) == 0)
    {
        key = BinkGetKeyFrame(bink, frame, BINKGETKEYPREVIOUS);
    }
    else if (flags & BINKGOTOQUICKSOUND)
    {
        ReadFrame(bink, frame);
        io.Working = 0;
        return;
    }

    // frames before the key frame are only decoded for their sound
    u32 video = 0;
    if (key > start)
    {
        video = bink->videoon;
        bink->videoon = 0;
    }
    else
    {
        start = key;
    }
    if (frame < current || start > current)
    {
        ReadFrame(bink, start);
        if (start == frame)
        {
            io.Working = 0;
            return;
        }
    }
    BinkThreadLock(gSoundThread, &bink->soundthread);
    const u32 soundon = bink->soundon;
    if (soundon)
        BinkSetSoundOnOff(bink, 0);
    if (bink->FrameNum != bink->lastdecompframe)
    {
        BinkDoFrame(bink);
        bink->keepmaskplane = 1;
    }
    BinkNextFrame(bink);
    while (bink->FrameNum != frame)
    {
        if (video && bink->FrameNum == key)
        {
            video = 0;
            bink->videoon = 1;
        }
        BinkDoFrame(bink);
        bink->keepmaskplane = 1;
        BinkNextFrame(bink);
    }
    bink->startsynctime = 0;
    bink->pausetime = 0;
    if (video)
        bink->videoon = 1;
    BinkThreadUnlock(gSoundThread, &bink->soundthread);
    if (soundon)
        BinkSetSoundOnOff(bink, 1);
    io.Working = 0;
}

void BinkClose(HBINK bink)
{
    if (!bink)
        return;
    BinkPipeClose(bink);
    BinkPause(bink, 1);
    BINKIO& io = bink->bio;
    BINKTHREAD* ioThread = (bink->OpenFlags & BINKNOTHREADEDIO) || bink->preloadptr ? nullptr : gIoThread;
    BINKTHREAD* soundThread = bink->playingtracks ? gSoundThread : nullptr;
    const s32 ended = BinkThreadRemoveUsers(ioThread, &io.ThreadUser, soundThread, &bink->soundthread, 1);
    if (ended & 1)
        gIoThread = nullptr;
    if (ended & 2)
        gSoundThread = nullptr;
    for (u32 i = 0; i < bink->playingtracks; ++i)
    {
        BINKSND& sound = bink->bsnd[i];
        sound.Close(&sound);
        BinkAudioDecompressClose(sound.sndcomp);
        RadFree(sound.sndbuf);
    }
    if (!bink->preloadptr)
    {
        io.Close(&io);
        RadFree(bink->ioptr);
    }
    else if ((bink->OpenFlags & BINKFROMMEMORY) == 0)
    {
        RadFree(bink->preloadptr);
    }
    RadFree(bink->ownbuffers);
    std::memset(bink, 0, sizeof(BINK));
    RadFree(bink);
}
