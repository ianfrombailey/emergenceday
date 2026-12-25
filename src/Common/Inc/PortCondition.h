// a condition variable for std::mutex. on the vita it sleeps in PortLock.h's list: the C library's loses a wake now and then,
// and both sides of a handshake then sleep for good.
#pragma once

#include <condition_variable>
#include <mutex>

#if defined(__vita__)

#include <atomic>
#include <chrono>
#include <cstdint>

#include "PortLock.h"

namespace port {

class Condition {
public:
    Condition() = default;
    Condition(const Condition&) = delete;
    Condition& operator=(const Condition&) = delete;

    // may return early
    void wait(std::unique_lock<std::mutex>& lock)
    {
        // (read with the mutex held: a notify that comes once it is let go changes it)
        const uint32_t seen = Notified.load();
        lock.unlock();
        park::Sleep(this, [this, seen] { return Notified.load() == seen; });
        lock.lock();
    }
    template <class Ready> void wait(std::unique_lock<std::mutex>& lock, Ready ready)
    {
        while (!ready())
            wait(lock);
    }
    // looks every millisecond
    template <class Rep, class Period, class Ready>
    bool wait_for(std::unique_lock<std::mutex>& lock, const std::chrono::duration<Rep, Period>& time, Ready ready)
    {
        const auto end = std::chrono::steady_clock::now() + time;
        while (!ready()) {
            if (std::chrono::steady_clock::now() >= end)
                return false;
            lock.unlock();
            sceKernelDelayThread(1000);
            lock.lock();
        }
        return true;
    }
    void notify_one()
    {
        Notified.fetch_add(1);
        park::WakeOne(this, false);
    }
    void notify_all()
    {
        Notified.fetch_add(1);
        while (park::WakeOne(this, false)) {
        }
    }

private:
    std::atomic<uint32_t> Notified{0};
};

}

#else

namespace port {

using Condition = std::condition_variable;

}

#endif
