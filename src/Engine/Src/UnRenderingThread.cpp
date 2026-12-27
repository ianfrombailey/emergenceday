// the thread that draws. it takes its commands from the ring buffer.
#include "UnRenderingThread.h"
#include "PortThread.h"

#include <thread>
#include <utility>

#include "UnInit.h"
#include "UnMisc.h"
#include "UnTickable.h"

#if defined(__vita__)
extern "C" unsigned int _pthread_stack_default_user;
#endif
extern std::thread* GRenderingThread;
extern UBOOL GIsRenderingSuspended;
static UBOOL GHasReleasedThreadOwnership; // 82bfaa1c

// the host's device belongs to no thread, only the state is kept
void AcquireThreadOwnership() { GHasReleasedThreadOwnership = 0; }
void ReleaseThreadOwnership() { GHasReleasedThreadOwnership = 1; }

// 82444db0: movies go on while the game does not draw
static void TickRenderingTickables()
{
    static DOUBLE lastTickTime = appSeconds();
    const DOUBLE time = appSeconds();
    const FLOAT deltaTime = static_cast<FLOAT>(time - lastTickTime);
    INT ticked = 0;
    for (INT i = 0; i < FTickableOnRenderThread::Objects.Num(); i++) {
        FTickableOnRenderThread* const object = FTickableOnRenderThread::Objects(i);
        if (!object->IsTickable())
            continue;
        if (GIsRenderingSuspended)
            AcquireThreadOwnership();
        object->Tick(deltaTime);
        ticked++;
    }
    lastTickTime = time;
    if (!ticked && GIsRenderingSuspended)
        ReleaseThreadOwnership();
}

// 82444ef0
static void RenderingThreadMain()
{
#if defined(__vita__)
    port::SetThread("render", port::RenderPriority);
#endif
    while (GIsThreadedRendering) {
        while (FRenderCommand* const command = GRenderCommandBuffer.BeginRead()) {
            const INT size = command->Execute();
            command->~FRenderCommand();
            GRenderCommandBuffer.FinishRead(size);
        }
        // the console shows its message for a disc that can not be read here
        if (GIsCriticalError)
            return;
        appSleep(0);
        TickRenderingTickables();
    }
}

void StartRenderingThread()
{
    GIsThreadedRendering = 1;
#if defined(__vita__)
    // (the passes nest frames of 17 KB: twice the stack the other threads get)
    const unsigned int others = std::exchange(_pthread_stack_default_user, 512u * 1024);
#endif
    GRenderingThread = new std::thread(RenderingThreadMain);
#if defined(__vita__)
    _pthread_stack_default_user = others;
#endif
}

void StopRenderingThread()
{
    if (!GIsThreadedRendering)
        return;
    FPendingCleanupObjects* const pending = GPendingCleanupObjects;
    GPendingCleanupObjects = nullptr;
    INT fence = 0;
    BeginFence(fence);
    WaitForFence(fence);
    GIsThreadedRendering = 0;
    GRenderingThread->join();
    delete GRenderingThread;
    GRenderingThread = nullptr;
    delete pending;
}
