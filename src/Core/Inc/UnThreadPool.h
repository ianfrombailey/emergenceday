// threads that wait for work.
#pragma once

#include <condition_variable>
#include <mutex>
#include <thread>
#include <vector>

#include "UnSecureHash.h"

// 8210620c, with its threads (821061fc) as one class: they take the work in the order it came
class FQueuedThreadPoolThreads final : public FQueuedThreadPool {
public:
    ~FQueuedThreadPoolThreads() override; // 0x00, 8243aa88
    void Create(DWORD threadCount);       // 0x04, 8243aaf8
    void Destroy();                       // 0x08, 825885d8, work that has not started is given up
    void AddQueuedWork(FQueuedWork* work) override;

private:
    void Run();

    TArray<FQueuedWork*> QueuedWork;   // 0x04
    std::vector<std::thread> Threads;  // 0x10
    std::mutex Mutex;                  // 0x1c
    std::condition_variable WorkAdded;
    bool bTimeToDie = false;
};
