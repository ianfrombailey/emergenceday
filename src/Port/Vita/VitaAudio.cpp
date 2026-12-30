// the vita's sound output: a bgm port, which takes the mixer's rate, fed by its own thread.
#include "AudioKernels.h"
#include "PortAudio.h"
#include "HostVita.h"
#include "PortCensus.h"
#include "VitaPort.h"

#include <algorithm>
#include <atomic>
#include <cstdlib>

#include <psp2/audioout.h>
#include <psp2/io/fcntl.h>
#include <psp2/kernel/threadmgr.h>

namespace {

constexpr int Grain = 512; // frames per output

SceUID GThread = -1;
int GPort = -1;
unsigned GRate = 48000;
port::AudioRender GRender;
void* GUser;
std::atomic<bool> GRunning{false};

// blocks mixed ahead: one that takes longer than its own length (a wave's index is made, a lock is held, the card is busy) is made
// up for by the next ones, where it was a gap in the sound before. EDAY_AUDIO_AHEAD=n: how many of 10.7 ms each, 1 to 8 (3)
constexpr int MostAhead = 8;
short GBlocks[MostAhead][Grain * 2];
int GAhead = 3;
SceUID GFree = -1, GFull = -1; // counts of blocks to fill and to play
SceUID GFeeder = -1;
std::atomic<unsigned> GGaps{0};
bool GInGap = false;      // of the feeder alone
constexpr int Ramp = 128; // frames

// mixes, and sleeps when all blocks are full
int AudioThread(SceSize, void*)
{
    host::NoteThread("audio out");
    static float mixed[Grain * 2];
    for (int block = 0; GRunning.load(); block = (block + 1) % GAhead) {
        {
            CENSUS_SCOPE("audio/output", "thread: idle, waiting for the port");
            // (a wait the kernel refuses: a block's time, or a thread this far up would take a core for itself)
            if (sceKernelWaitSema(GFree, 1, nullptr) < 0)
                sceKernelDelayThread(Grain * 1000000u / GRate);
        }
        if (!GRunning.load())
            break;
        {
            CENSUS_SCOPE("audio/output", "thread audio: mixer render (512 frames)");
            GRender(mixed, Grain, GUser);
        }
        port::audio::ToS16(mixed, GBlocks[block], Grain * 2);
        // dev aid: EDAY_AUDIO_OUT=1 keeps what is played in audio.pcm (16 bit stereo)
        static const SceUID dump = std::getenv("EDAY_AUDIO_OUT") ? sceIoOpen("ux0:data/emergenceday/audio.pcm", SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0666) : -1;
        if (dump >= 0)
            sceIoWrite(dump, GBlocks[block], sizeof(GBlocks[block]));
        sceKernelSignalSema(GFull, 1);
    }
    return 0;
}

// gives the port one block after the other. does nothing else, so nothing makes it late
int FeederThread(SceSize, void*)
{
    host::NoteThread("audio feed");
    static short out[2][Grain * 2];
    short last[2] = {};
    int buffer = 0;
    // (the first block is waited for)
    sceKernelWaitSema(GFull, 1, nullptr);
    sceKernelSignalSema(GFull, 1);
    for (int block = 0; GRunning.load(); buffer ^= 1) {
        short* const to = out[buffer];
        if (sceKernelPollSema(GFull, 1) >= 0) {
            __builtin_memcpy(to, GBlocks[block], sizeof(out[0]));
            block = (block + 1) % GAhead;
            sceKernelSignalSema(GFree, 1);
            // after a gap the sound comes up again
            if (GInGap)
                for (int i = 0; i < Ramp * 2; i++)
                    to[i] = static_cast<short>(to[i] * (i / 2) / Ramp);
            GInGap = false;
        } else {
            // nothing is ready: down to silence instead of a step
            for (int i = 0; i < Grain * 2; i++)
                to[i] = GInGap || i / 2 >= Ramp ? short(0) : static_cast<short>(last[i & 1] * (Ramp - i / 2) / Ramp);
            GInGap = true;
            GGaps.fetch_add(1, std::memory_order_relaxed);
        }
        last[0] = to[Grain * 2 - 2];
        last[1] = to[Grain * 2 - 1];
        // blocks until the port can take more, which paces both threads
        // (with no port, or one that takes nothing, the time passes as if it played: movies follow the sound's clock, and a loop
        // that never waits would keep a core from the game)
        if (GPort < 0 || sceAudioOutOutput(GPort, to) < 0)
            sceKernelDelayThread(Grain * 1000000u / GRate);
    }
    if (GPort >= 0)
        sceAudioOutOutput(GPort, nullptr);
    return 0;
}

}

namespace port {

// (a port that does not take the rate is asked for the usual one, which the main port knows as well)
int PickAudioRate(int wanted)
{
    GPort = sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_BGM, Grain, wanted, SCE_AUDIO_OUT_MODE_STEREO);
    if (GPort >= 0)
        return wanted;
    vita::Log("audio: no port at %d Hz (0x%08x), 48000 instead", wanted, static_cast<unsigned>(GPort));
    return 48000;
}

bool StartAudio(int sampleRate, AudioRender render, void* user)
{
    if (GPort < 0)
        GPort = sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_BGM, Grain, sampleRate, SCE_AUDIO_OUT_MODE_STEREO);
    if (GPort < 0) {
        // (the other kind of port, which knows this rate only)
        const int refused = GPort;
        if (sampleRate == 48000)
            GPort = sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_MAIN, Grain, sampleRate, SCE_AUDIO_OUT_MODE_STEREO);
        vita::Log("audio: no music port at %d Hz (0x%08x), main port 0x%08x%s", sampleRate, static_cast<unsigned>(refused), static_cast<unsigned>(GPort),
                  GPort < 0 ? ": the game is silent" : "");
    }
    GRate = static_cast<unsigned>(sampleRate);
    // (a block is longer at a lower rate: two of 16 ms are the head start of three of 10.7)
    if (sampleRate < 48000)
        GAhead = 2;
    GRender = render;
    GUser = user;
    GRunning.store(true);
    if (const char* const ahead = std::getenv("EDAY_AUDIO_AHEAD"))
        GAhead = std::clamp(std::atoi(ahead), 1, MostAhead);
    GFree = sceKernelCreateSema("audio free", 0, GAhead, MostAhead, nullptr);
    GFull = sceKernelCreateSema("audio full", 0, 0, MostAhead, nullptr);
    // above the game's threads, so a busy frame does not starve the mixer; the feeder above the mixer
    GThread = sceKernelCreateThread("audio", AudioThread, 96, 64 * 1024, 0, SCE_KERNEL_CPU_MASK_USER_ALL, nullptr);
    GFeeder = sceKernelCreateThread("audio feed", FeederThread, 80, 16 * 1024, 0, SCE_KERNEL_CPU_MASK_USER_ALL, nullptr);
    if (GFree < 0 || GFull < 0 || GThread < 0 || GFeeder < 0 || sceKernelStartThread(GThread, 0, nullptr) < 0 || sceKernelStartThread(GFeeder, 0, nullptr) < 0) {
        vita::Log("audio: no thread (0x%08x 0x%08x)", GThread, GFeeder);
        GRunning.store(false);
        if (GPort >= 0)
            sceAudioOutReleasePort(GPort);
        GPort = -1;
        return false;
    }
    vita::Log("audio: open at %d Hz", sampleRate);
    return true;
}

unsigned TakeAudioGaps() { return GGaps.exchange(0, std::memory_order_relaxed); }

void StopAudio()
{
    if (GThread < 0)
        return;
    GRunning.store(false);
    sceKernelSignalSema(GFree, 1);
    sceKernelSignalSema(GFull, 1);
    for (SceUID* const thread : {&GThread, &GFeeder}) {
        sceKernelWaitThreadEnd(*thread, nullptr, nullptr);
        sceKernelDeleteThread(*thread);
        *thread = -1;
    }
    for (SceUID* const sema : {&GFree, &GFull}) {
        sceKernelDeleteSema(*sema);
        *sema = -1;
    }
    if (GPort >= 0)
        sceAudioOutReleasePort(GPort);
    GPort = -1;
}

}
