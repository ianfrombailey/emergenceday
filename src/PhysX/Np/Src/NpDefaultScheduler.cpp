#include "NpDefaultScheduler.h"

#define SCHEDULER_FILE NX_SOURCE_FILE("Physics\\src\\NpDefaultScheduler.cpp")

// 829727b8
void NpDefaultScheduler::addTask(NxUserTask* task)
{
    bool wasEmpty;
    {
        const std::lock_guard<port::RecursiveLock> guard(Mutex);
        wasEmpty = Simulation.Tasks.empty();
        Simulation.Tasks.push_back(task);
    }
    if (wasEmpty)
    {
        WorkersWake.Set();
        PollersWake.Set();
    }
}

// 82972950
void NpDefaultScheduler::addBackgroundTask(NxUserTask* task)
{
    bool wasEmpty;
    {
        const std::lock_guard<port::RecursiveLock> guard(Mutex);
        wasEmpty = Background.Tasks.empty();
        Background.Tasks.push_back(task);
    }
    if (wasEmpty)
        BackgroundWake.Set();
}

// 82972ae0
NxUserTask* NpDefaultScheduler::TakeTask()
{
    {
        const std::lock_guard<port::RecursiveLock> guard(Mutex);
        if (Finished || ShutDown)
            return nullptr;
        if (!Simulation.Tasks.empty())
        {
            NxUserTask* task = Simulation.Tasks.front();
            Simulation.Tasks.pop_front();
            ++Simulation.Running;
            return task;
        }
    }
    PollersWake.Reset();
    WorkersWake.Reset();
    // a task can come in just before the reset.
    const std::lock_guard<port::RecursiveLock> guard(Mutex);
    if (!Simulation.Tasks.empty())
    {
        PollersWake.Set();
        WorkersWake.Set();
    }
    return nullptr;
}

// 82972ca0
NxUserTask* NpDefaultScheduler::TakeBackgroundTask()
{
    {
        const std::lock_guard<port::RecursiveLock> guard(Mutex);
        if (ShutDown)
            return nullptr;
        if (!Background.Tasks.empty())
        {
            NxUserTask* task = Background.Tasks.front();
            Background.Tasks.pop_front();
            ++Background.Running;
            return task;
        }
    }
    BackgroundWake.Reset();
    const std::lock_guard<port::RecursiveLock> guard(Mutex);
    if (!Background.Tasks.empty())
        BackgroundWake.Set();
    return nullptr;
}

NpPollResult NpDefaultScheduler::Execute(Queue& queue, NxUserTask* task)
{
    task->execute();
    --queue.Running;
    return NP_WORK_DONE;
}

// 82972e40
NpPollResult NpDefaultScheduler::PollForWork(u32 waitType)
{
    if (waitType > NP_WAIT_SHUTDOWN)
    {
        NxReportError(NXE_INVALID_PARAMETER, SCHEDULER_FILE, 0x193, nullptr, "Invalid wait type passed to pollForWork()");
        return NP_NO_WORK;
    }
    for (;;)
    {
        if (NxUserTask* task = TakeTask())
            return Execute(Simulation, task);
        if (waitType == NP_WAIT_NONE)
            return NP_NO_WORK;
        {
            const std::lock_guard<port::RecursiveLock> guard(Mutex);
            if (ShutDown)
                return NP_SHUT_DOWN;
            if (Finished && waitType == NP_WAIT_SIMULATION)
                return NP_FINISHED;
        }
        (waitType == NP_WAIT_SIMULATION ? PollersWake : WorkersWake).Wait();
    }
}

// 82973108
NpPollResult NpDefaultScheduler::PollForBackgroundWork(u32 waitType)
{
    if (waitType != NP_WAIT_NONE && waitType != NP_WAIT_SHUTDOWN)
    {
        NxReportError(NXE_INVALID_PARAMETER, SCHEDULER_FILE, 0x1c4, nullptr, "Invalid wait type passed to pollForWork()");
        return NP_NO_WORK;
    }
    for (;;)
    {
        if (NxUserTask* task = TakeBackgroundTask())
            return Execute(Background, task);
        if (waitType == NP_WAIT_NONE)
            return NP_NO_WORK;
        {
            const std::lock_guard<port::RecursiveLock> guard(Mutex);
            if (ShutDown)
                return NP_SHUT_DOWN;
        }
        BackgroundWake.Wait();
    }
}

// 82973598
void NpDefaultScheduler::waitTasksComplete()
{
    while (PollForWork(NP_WAIT_NONE) == NP_WORK_DONE) {}
    while (Simulation.Running != 0)
        std::this_thread::sleep_for(std::chrono::microseconds(50)); // (yield is empty on the vita)
}

// 82973488
void NpDefaultScheduler::WaitBackgroundTasksComplete()
{
    while (PollForBackgroundWork(NP_WAIT_NONE) == NP_WORK_DONE) {}
    while (Background.Running != 0)
        std::this_thread::sleep_for(std::chrono::microseconds(50)); // (yield is empty on the vita)
}

// 82973298
void NpDefaultScheduler::Reset()
{
    const std::lock_guard<port::RecursiveLock> guard(Mutex);
    if (ShutDown)
        return;
    Finished = false;
    if (Simulation.Tasks.empty())
        PollersWake.Reset();
}

// 82973390
void NpDefaultScheduler::Finish()
{
    waitTasksComplete();
    const std::lock_guard<port::RecursiveLock> guard(Mutex);
    if (ShutDown)
        return;
    Finished = true;
    PollersWake.Set();
}

// 829737c8
void NpDefaultScheduler::Shutdown()
{
    waitTasksComplete();
    WaitBackgroundTasksComplete();
    const std::lock_guard<port::RecursiveLock> guard(Mutex);
    Finished = true;
    ShutDown = true;
    WorkersWake.Set();
    PollersWake.Set();
    BackgroundWake.Set();
}
