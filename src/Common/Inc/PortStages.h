// port: a few always-on stage timers for the hardware logs: the main per-frame stages of each thread, two clock reads a
// call, printed every 10 s as one line of ms a frame. kept to ~20 places (the census is the tool for detail)
#pragma once

#include <atomic>
#include <cstdint>

namespace port::stages {

struct Stage {
    const char* Name;
    std::atomic<uint64_t> Micros{0};
    std::atomic<uint64_t> Inner{0}; // of Micros, spent in stages begun inside this one on the same thread
    std::atomic<uint32_t> Calls{0};
    Stage* Next = nullptr;
    uint64_t Before = 0; // Micros at the last present
    explicit Stage(const char* name);
};

uint64_t Now();

// the scope that is open on this thread, null when none is
struct Scope;
Scope*& Open();

struct Scope {
    Stage& To;
    Scope* const Outer;
    uint64_t Inner = 0;
    uint64_t Start = Now();
    explicit Scope(Stage& to) : To(to), Outer(Open()) { Open() = this; }
    ~Scope()
    {
        const uint64_t took = Now() - Start;
        To.Micros.fetch_add(took, std::memory_order_relaxed);
        To.Inner.fetch_add(Inner, std::memory_order_relaxed);
        To.Calls.fetch_add(1, std::memory_order_relaxed);
        if (Outer)
            Outer->Inner += took;
        Open() = Outer;
    }
};

// once a frame (the game's present): every 10 s one log line of each stage's ms and calls a frame (a stage with others inside it
// has its own share after the whole: "12.30 own 4.10"), and one for each frame over
// EDAY_SLOW_MS (200) with what the stages took in it, the longest first
void Frame();

}

#define STAGE_JOIN2(a, b) a##b
#define STAGE_JOIN(a, b) STAGE_JOIN2(a, b)
// the time from here to the end of the block, for the hardware log's stage line
#define STAGE_SCOPE(name) \
    static port::stages::Stage STAGE_JOIN(stageNode, __LINE__)(name); \
    port::stages::Scope STAGE_JOIN(stageScope, __LINE__)(STAGE_JOIN(stageNode, __LINE__))
