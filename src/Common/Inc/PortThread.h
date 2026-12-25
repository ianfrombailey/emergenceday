// what each thread of the engine is called and which goes first when more want to run than the vita has cores. each step of a
// chain stands above the one that feeds it (game, then render, then gpu), what a thread waits for stands above it, and work
// that can wait stands below. the vita leaves a core to a thread until one above it wakes.
#pragma once

#if defined(__vita__)

#include <cstdlib>

#include <psp2/kernel/threadmgr.h>

namespace host {
void NoteThread(const char* name); // (HostVita.h)
}

namespace port {

// lower goes first, 160 is the game's own thread
enum : int { GpuPriority = 148, PhysicsPriority = 150, RenderPriority = 154, FilePriority = 156, MoviePriority = 157, WorkPriority = 166 };

// EDAY_NO_THREAD_ORDER=1 leaves them level
inline void SetThread(const char* name, int priority)
{
    host::NoteThread(name);
    static const bool level = std::getenv("EDAY_NO_THREAD_ORDER") != nullptr;
    if (!level)
        sceKernelChangeThreadPriority(sceKernelGetThreadId(), priority);
}

}

#endif
