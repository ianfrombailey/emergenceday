// hands the parts of a step to the scheduler of the scene.
#pragma once

#include "CoreArray.h"
#include "NxScene.h"
#include "PortLock.h"
#include "PxsTask.h"

#include <mutex>
#include <vector>

class SubTasks;

// 82078090
class SubTask final : public NxUserTask, public PxcSListEntry
{
public:
    void execute() override;                            // 829eff58

    SubTasks* Owner = nullptr;                          // 08
    PxdTaskFunction Function = nullptr;                 // 0c
    void* Data = nullptr;                               // 10
};

class SubTasks : public CoreObject
{
public:
    explicit SubTasks(NxUserScheduler* scheduler) : Scheduler(scheduler) {}
    ~SubTasks();                                        // 82990ae0
    SubTasks(const SubTasks&) = delete;
    SubTasks& operator=(const SubTasks&) = delete;

    // what the low level calls, user is the object.
    static void Run(s32 op, PxdTaskFunction function, void* data, void* user);  // 829f01a8
    void Release(SubTask* task) { Free.Push(task); }

private:
    static constexpr u32 BLOCK_SIZE = 64;
    SubTask* Grow();                                    // 829effa8

    NxUserScheduler* Scheduler;                         // 00
    port::Lock Mutex;                                   // 08
    std::vector<SubTask*> Blocks;                       // 0c
    PxcSList Free;                                      // 20
};
