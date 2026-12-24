#include "NpThread.h"

void NpEvent::Set()
{
    {
        const std::lock_guard<std::mutex> guard(Mutex);
        State = true;
    }
    Changed.notify_all();
}

void NpEvent::Reset()
{
    const std::lock_guard<std::mutex> guard(Mutex);
    State = false;
}

void NpEvent::Wait()
{
    std::unique_lock<std::mutex> guard(Mutex);
    Changed.wait(guard, [this] { return State; });
}

bool NpEvent::IsSet()
{
    const std::lock_guard<std::mutex> guard(Mutex);
    return State;
}

void NpThread::Start()
{
    if (!Thread.joinable())
        Thread = std::thread([this] { Run(); });
}

void NpThread::Wait()
{
    if (Thread.joinable())
        Thread.join();
}
