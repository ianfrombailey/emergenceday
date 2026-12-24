// waiting for the render thread.
#include <thread>
#include "EngineXdk.h"
#include "UnRenderingThread.h"

void ReleasePendingResources(); // 825888d0, frees what the device no longer reads

namespace {
// 824454c8
struct FReleasePendingResourcesCommand : FRenderCommand {
    DWORD Execute() override
    {
        ReleasePendingResources();
        return sizeof(*this);
    }
    const TCHAR* DescribeCommand() const override { return TEXT("DeleteResources"); }
};

void WaitForRenderThread()
{
    INT fence = 0;
    BeginFence(fence);
    WaitForFence(fence);
}
} // namespace

std::thread* GRenderingThread = nullptr; // 82bfa38c

// 82445210: without a thread of its own everything draws in the caller's
UBOOL IsInRenderingThread() { return !GRenderingThread || GRenderingThread->get_id() == std::this_thread::get_id(); }

// 824453f8: what is to be freed waits for a frame, so it takes two rounds
void FlushRenderingCommands()
{
    WaitForRenderThread();
    Xdk::FinishDevice();
    for (INT i = 0; i < 2; i++) {
        if (GIsThreadedRendering)
            EnqueueRenderCommand<FReleasePendingResourcesCommand>();
        else
            ReleasePendingResources();
    }
    WaitForRenderThread();
}
