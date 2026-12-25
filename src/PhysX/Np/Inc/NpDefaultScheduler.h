// the scheduler of a scene that got none from the game: two queues that the worker threads and the pollers empty.
#pragma once

#include "NpThread.h"
#include "PortLock.h"
#include "NxScene.h"

#include <deque>

enum NpPollResult : u32
{
    NP_NO_WORK = 0,
    NP_WORK_DONE = 1,
    NP_FINISHED = 2,
    NP_SHUT_DOWN = 3,
};

enum NpWaitType : u32
{
    NP_WAIT_NONE = 0,
    NP_WAIT_SIMULATION = 1,     // ends with the simulation
    NP_WAIT_SHUTDOWN = 2,       // for the worker threads, ends with the scene
};

class NpDefaultScheduler final : public NxUserScheduler
{
public:
    void addTask(NxUserTask* task) override;
    void addBackgroundTask(NxUserTask* task) override;
    void waitTasksComplete() override;

    // run one task.
    NpPollResult PollForWork(u32 waitType);
    NpPollResult PollForBackgroundWork(u32 waitType);
    // a simulation starts.
    void Reset();
    // its results are fetched.
    void Finish();
    void Shutdown();

private:
    struct Queue
    {
        std::deque<NxUserTask*> Tasks;
        std::atomic<u32> Running{0};
    };

    NxUserTask* TakeTask();
    NxUserTask* TakeBackgroundTask();
    void WaitBackgroundTasksComplete();
    static NpPollResult Execute(Queue& queue, NxUserTask* task);

    port::RecursiveLock Mutex;                         // 04
    bool Finished = true;                               // 10
    bool ShutDown = false;                              // 11
    Queue Simulation;                                   // 14, 3c
    Queue Background;                                   // 28, 40
    // the console makes an event at 44 too, without any use.
    NpEvent PollersWake;                                // 48
    NpEvent WorkersWake;                                // 4c
    NpEvent BackgroundWake;                             // 50
};
