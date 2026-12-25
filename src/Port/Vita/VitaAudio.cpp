// the vita's sound output: a bgm port, which takes the mixer's rate, fed by its own thread.
#include "AudioKernels.h"
#include "PortAudio.h"
#include "HostVita.h"
#include "PortCensus.h"
#include "VitaPort.h"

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

int AudioThread(SceSize, void*)
{
    host::NoteThread("audio out");
    static float mixed[Grain * 2];
    static short out[2][Grain * 2];
    int buffer = 0;
    while (GRunning.load()) {
        {
            CENSUS_SCOPE("audio/output", "thread audio: mixer render (512 frames)");
            GRender(mixed, Grain, GUser);
        }
        {
            CENSUS_SCOPE("audio/output", "floats turned to 16 bit");
            port::audio::ToS16(mixed, out[buffer], Grain * 2);
        }
        // dev aid: EDAY_AUDIO_OUT=1 keeps what is played in audio.pcm (16 bit stereo)
        static const SceUID dump = std::getenv("EDAY_AUDIO_OUT") ? sceIoOpen("ux0:data/emergenceday/audio.pcm", SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0666) : -1;
        if (dump >= 0)
            sceIoWrite(dump, out[buffer], sizeof(out[buffer]));
        // blocks until the port can take more, which paces the thread
        CENSUS_SCOPE("audio/output", "thread: idle, waiting for the port");
        // (with no port, or one that takes nothing, the time passes as if it played: movies follow the sound's clock, and a loop
        // that never waits would keep a core from the game)
        if (GPort < 0 || sceAudioOutOutput(GPort, out[buffer]) < 0)
            sceKernelDelayThread(Grain * 1000000u / GRate);
        buffer ^= 1;
    }
    if (GPort >= 0)
        sceAudioOutOutput(GPort, nullptr);
    return 0;
}

}

namespace port {

bool StartAudio(int sampleRate, AudioRender render, void* user)
{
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
    GRender = render;
    GUser = user;
    GRunning.store(true);
    // above the game's threads, so a busy frame does not starve the mixer; on whichever core is free
    GThread = sceKernelCreateThread("audio", AudioThread, 96, 64 * 1024, 0, SCE_KERNEL_CPU_MASK_USER_ALL, nullptr);
    if (GThread < 0 || sceKernelStartThread(GThread, 0, nullptr) < 0) {
        vita::Log("audio: no thread (0x%08x)", GThread);
        GRunning.store(false);
        if (GPort >= 0)
            sceAudioOutReleasePort(GPort);
        GPort = -1;
        return false;
    }
    vita::Log("audio: open at %d Hz", sampleRate);
    return true;
}

void StopAudio()
{
    if (GThread < 0)
        return;
    GRunning.store(false);
    sceKernelWaitThreadEnd(GThread, nullptr, nullptr);
    sceKernelDeleteThread(GThread);
    GThread = -1;
    if (GPort >= 0)
        sceAudioOutReleasePort(GPort);
    GPort = -1;
}

}
