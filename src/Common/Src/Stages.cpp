// port: the stage timers' list and their line (PortStages.h)
#include "PortStages.h"

#include <algorithm>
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

Scope*& Open()
{
    static thread_local Scope* open = nullptr;
    return open;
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
    if (off)
        return;
    static uint64_t lastFrame = now;
    static const uint64_t slow = (std::getenv("EDAY_SLOW_MS") ? uint64_t(std::max(std::atoi(std::getenv("EDAY_SLOW_MS")), 1)) : 200) * 1000;
    const uint64_t took = now - lastFrame;
    lastFrame = now;
    // the longest stages of this frame. a stage of another thread counts in the frame it ends in
    constexpr int Shown = 8;
    struct {
        const char* Name;
        uint64_t Micros;
    } longest[Shown] = {};
    for (Stage* stage = GFirst.load(); stage; stage = stage->Next) {
        const uint64_t micros = stage->Micros.load(std::memory_order_relaxed), here = micros - stage->Before;
        stage->Before = micros;
        if (took < slow || here < 5000 || here <= longest[Shown - 1].Micros)
            continue;
        longest[Shown - 1] = {stage->Name, here};
        for (int i = Shown - 1; i && longest[i].Micros > longest[i - 1].Micros; i--)
            std::swap(longest[i], longest[i - 1]);
    }
    if (took >= slow) {
        std::string line;
        char part[96];
        for (const auto& one : longest)
            if (one.Name) {
                std::snprintf(part, sizeof(part), " | %s %.0f", one.Name, double(one.Micros) / 1000.0);
                line += part;
            }
        std::fprintf(stderr, "slow frame: %.0f ms, of it%s\n", double(took) / 1000.0, line.empty() ? " nothing the stages know" : line.c_str());
    }
    if (now - last < 10000000)
        return;
    std::string line = "stages, ms a frame (calls):";
    char part[128];
    for (Stage* stage = GFirst.load(); stage; stage = stage->Next) {
        const uint64_t micros = stage->Micros.exchange(0, std::memory_order_relaxed);
        stage->Before = 0;
        const uint64_t inner = stage->Inner.exchange(0, std::memory_order_relaxed);
        const uint32_t calls = stage->Calls.exchange(0, std::memory_order_relaxed);
        if (!calls)
            continue;
        if (inner && inner <= micros)
            std::snprintf(part, sizeof(part), " | %s %.2f own %.2f (%.1f)", stage->Name, double(micros) / 1000.0 / frames, double(micros - inner) / 1000.0 / frames,
                          double(calls) / frames);
        else
            std::snprintf(part, sizeof(part), " | %s %.2f (%.1f)", stage->Name, double(micros) / 1000.0 / frames, double(calls) / frames);
        line += part;
    }
    std::fprintf(stderr, "%s; %u frames in %.1f s\n", line.c_str(), unsigned(frames), double(now - last) / 1e6);
    frames = 0;
    last = now;
}

}
