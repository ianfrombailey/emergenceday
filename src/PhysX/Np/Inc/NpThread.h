// threads and events of the outer layer.
#pragma once

#include "Decomp.h"

#include <atomic>
#include <condition_variable>
#include <mutex>
#include <thread>

// stays set until it is reset.
class NpEvent
{
public:
    void Set();                                         // 829722f8
    void Reset();                                       // 829722f0
    void Wait();                                        // 82972300
    bool IsSet();

private:
    std::mutex Mutex;
    std::condition_variable Changed;
    bool State = false;
};

class NpThread
{
public:
    NpThread() = default;                               // 82970a48
    virtual ~NpThread() { Wait(); }                     // 82970cc0
    NpThread(const NpThread&) = delete;
    NpThread& operator=(const NpThread&) = delete;

    void Start();                                       // 82970af0
    void RequestStop() { ++StopRequests; }              // 82970b58
    // until the thread is at its end.
    void Wait();                                        // 82970b80

protected:
    virtual void Run() = 0;
    bool ShouldStop() const { return StopRequests != 0; }   // 82970bd0

private:
    std::thread Thread;
    std::atomic<u32> StopRequests{0};
};
