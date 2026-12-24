// port: the stage timers' list and their line (PortStages.h)
#include "PortStages.h"

#include <cstdio>
#include <cstdlib>
#include <string>

#if defined(__vita__)
#include <psp2/kernel/processmgr.h>
#else
#include <chrono>
#endif

namespace port::stages {

static std::atomic<Stage*> GFirst{nullptr};

Stage::Stage(const char* name) : Name(name)
{
    Next = GFirst.load();
    while (!GFirst.compare_exchange_weak(Next, this)) {
    }
}

uint64_t Now()
{
#if defined(__vita__)
    return sceKernelGetProcessTimeWide();
#else
    return uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
#endif
}

void Frame()
{
    // dev aid: EDAY_NO_STAGES=1 leaves the line out
    static const bool off = std::getenv("EDAY_NO_STAGES") != nullptr;
    static uint64_t last = Now();
    static uint32_t frames;
    frames++;
    const uint64_t now = Now();
    if (off || now - last < 10000000)
        return;
    std::string line = "stages, ms a frame (calls):";
    char part[96];
    for (Stage* stage = GFirst.load(); stage; stage = stage->Next) {
        const uint64_t micros = stage->Micros.exchange(0, std::memory_order_relaxed);
        const uint32_t calls = stage->Calls.exchange(0, std::memory_order_relaxed);
        if (!calls)
            continue;
        std::snprintf(part, sizeof(part), " | %s %.2f (%.1f)", stage->Name, double(micros) / 1000.0 / frames, double(calls) / frames);
        line += part;
    }
    std::fprintf(stderr, "%s; %u frames in %.1f s\n", line.c_str(), unsigned(frames), double(now - last) / 1e6);
    frames = 0;
    last = now;
}

}
