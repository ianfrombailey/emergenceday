// locks for the port's busiest places (the kernel's objects, the critical sections, the d3d layer, the gpu submit).
#pragma once

#if defined(__vita__)

#include <atomic>
#include <chrono>
#include <cstdint>

#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>

#include "PortCensus.h"

namespace port {

// the time since the game started. the library's steady clock is the time of day here, which jumps when the user sets it
struct Clock {
    using duration = std::chrono::microseconds;
    using rep = duration::rep;
    using period = duration::period;
    using time_point = std::chrono::time_point<Clock>;
    static constexpr bool is_steady = true;
    static time_point now() { return time_point(duration(sceKernelGetProcessTimeWide())); }
};

// the thread register: one value for each thread, read without a call
inline uintptr_t ThreadRegister()
{
    uintptr_t value;
    asm volatile("mrc p15, 0, %0, c13, c0, 3" : "=r"(value));
    return value;
}

// where threads sleep for a lock: a list of sleepers by the lock's address, and a few kernel semaphores that go from one sleeper
// to the next.
namespace park {

struct Sleeper {
    const void* Key;
    SceUID Sema;
    std::atomic<int> Woken; // 1 woken, 2 woken and the lock is its own
    Sleeper* Next;
};

struct Row {
    std::atomic<bool> Busy;
    Sleeper* First;
    Sleeper* Last;
};

inline Row GRows[64];
inline std::atomic<SceUID> GSpare[48];
inline std::atomic<unsigned> GMade, GRefused, GSleeps;
// dev aid: told of each sleep and its lock, and with null of its end
inline void (*GNoteSleep)(const void* key) = nullptr;

inline Row& RowOf(const void* key)
{
    const uintptr_t at = reinterpret_cast<uintptr_t>(key);
    return GRows[((at >> 2) ^ (at >> 11)) & 63];
}

// (held for a few instructions. a holder put aside by a thread above it gets its core back at the delay)
inline void Take(Row& row)
{
    for (int looks = 0; row.Busy.exchange(true, std::memory_order_acquire); looks++) {
        if (looks < 64)
            asm volatile("yield");
        else
            sceKernelDelayThread(50);
    }
}

inline void Leave(Row& row)
{
    row.Busy.store(false, std::memory_order_release);
}

inline SceUID TakeSema()
{
    for (std::atomic<SceUID>& spare : GSpare) {
        if (spare.load(std::memory_order_relaxed) > 0) {
            const SceUID had = spare.exchange(0, std::memory_order_acquire);
            if (had > 0)
                return had;
        }
    }
    const SceUID made = sceKernelCreateSema("sleeper", 0, 0, 0x7fffffff, nullptr);
    if (made > 0) {
        GMade.fetch_add(1, std::memory_order_relaxed);
        return made;
    }
    GRefused.fetch_add(1, std::memory_order_relaxed);
    return 0;
}

inline void GiveSema(SceUID sema)
{
    if (sema <= 0)
        return;
    for (std::atomic<SceUID>& spare : GSpare) {
        SceUID none = 0;
        if (spare.compare_exchange_strong(none, sema, std::memory_order_release, std::memory_order_relaxed))
            return;
    }
    sceKernelDeleteSema(sema);
    GMade.fetch_sub(1, std::memory_order_relaxed);
}

// sleeps while stillHeld (asked with the row taken) says so. true when the waker gave the lock with the wake
template <class StillHeld> bool Sleep(const void* key, StillHeld stillHeld)
{
    Sleeper self;
    self.Key = key;
    self.Sema = TakeSema();
    self.Woken.store(0, std::memory_order_relaxed);
    self.Next = nullptr;
    Row& row = RowOf(key);
    Take(row);
    if (!stillHeld()) {
        Leave(row);
        GiveSema(self.Sema);
        return false;
    }
    if (row.Last)
        row.Last->Next = &self;
    else
        row.First = &self;
    row.Last = &self;
    Leave(row);
    GSleeps.fetch_add(1, std::memory_order_relaxed);
    // (a token left by an earlier sleeper's wake that came late is passed over: the wake is the flag. a wait the kernel
    // refuses, or no semaphore at all, is a look every half millisecond)
    if (GNoteSleep)
        GNoteSleep(key);
    int woken;
    while (!(woken = self.Woken.load(std::memory_order_acquire)))
        if (self.Sema <= 0 || sceKernelWaitSema(self.Sema, 1, nullptr) < 0)
            sceKernelDelayThread(500);
    if (GNoteSleep)
        GNoteSleep(nullptr);
    GiveSema(self.Sema);
    return woken == 2;
}

// false when nobody sleeps for it
inline bool WakeOne(const void* key, bool given)
{
    Row& row = RowOf(key);
    Take(row);
    Sleeper* before = nullptr;
    Sleeper* found = row.First;
    while (found && found->Key != key) {
        before = found;
        found = found->Next;
    }
    if (!found) {
        Leave(row);
        return false;
    }
    (before ? before->Next : row.First) = found->Next;
    if (row.Last == found)
        row.Last = before;
    // (the sleeper's block is its stack: nothing of it is read after the flag is set)
    const SceUID sema = found->Sema;
    found->Woken.store(given ? 2 : 1, std::memory_order_release);
    Leave(row);
    if (sema > 0)
        sceKernelSignalSema(sema, 1);
    return true;
}

}

// one atomic step when it is free. a thread that meets it held looks again for a moment (the holder runs on another core
// and is soon done), then sleeps in the list above. all zero is a free lock, and it owns nothing that needs freeing.
class Lock {
public:
    constexpr Lock() = default;
    Lock(const Lock&) = delete;
    Lock& operator=(const Lock&) = delete;

    void lock()
    {
        uint32_t state = 0;
        if (!State.compare_exchange_weak(state, Held, std::memory_order_acquire, std::memory_order_relaxed))
            LockSlow();
    }
    bool try_lock()
    {
        uint32_t state = State.load(std::memory_order_relaxed);
        while (!(state & Held))
            if (State.compare_exchange_weak(state, state | Held, std::memory_order_acquire, std::memory_order_relaxed))
                return true;
        return false;
    }
    void unlock()
    {
        uint32_t state = Held;
        if (!State.compare_exchange_strong(state, 0, std::memory_order_release, std::memory_order_relaxed))
            UnlockSlow();
    }

private:
    // the state: held, somebody may sleep for it, a sleeper woken twice in vain asks to be given it
    static constexpr uint32_t Held = 1, Sleepers = 2, HandOver = 4;

    void __attribute__((noinline)) LockSlow()
    {
        for (int looks = 0; looks < 100; looks++) {
            if (try_lock())
                return;
            asm volatile("yield");
        }
        CENSUS_SCOPE("system/locks", "slept for a port lock (d3d layer, gpu submit, critical sections, kernel objects)");
        int vain = 0;
        for (;;) {
            uint32_t state = State.load(std::memory_order_relaxed);
            if (!(state & Held)) {
                // (taken with the sleepers' mark: others may still sleep, the unlock then looks for them)
                if (State.compare_exchange_weak(state, state | Held | Sleepers, std::memory_order_acquire, std::memory_order_relaxed))
                    return;
                continue;
            }
            const uint32_t asked = state | Sleepers | (vain >= 2 ? HandOver : 0);
            if (asked != state && !State.compare_exchange_weak(state, asked, std::memory_order_relaxed, std::memory_order_relaxed))
                continue;
            if (park::Sleep(this, [this] { return (State.load(std::memory_order_relaxed) & (Held | Sleepers)) == (Held | Sleepers); }))
                return;
            vain++;
        }
    }
    void __attribute__((noinline)) UnlockSlow()
    {
        // asked for by a sleeper that lost it twice: it stays held and is that sleeper's with its wake
        if (State.load(std::memory_order_relaxed) & HandOver) {
            State.fetch_and(~HandOver, std::memory_order_relaxed);
            if (park::WakeOne(this, true))
                return;
        }
        // (let go first, then the wake: a sleeper on its way into the list sees it free there and does not sleep)
        if (State.exchange(0, std::memory_order_release) & Sleepers)
            park::WakeOne(this, false);
    }

    std::atomic<uint32_t> State{0};
};

// the same, taken again by the thread that holds it. it knows its owner by the thread register (a pthread mutex asks the
// kernel for the thread on each lock). all zero is a free one too
class RecursiveLock {
public:
    constexpr RecursiveLock() = default;
    RecursiveLock(const RecursiveLock&) = delete;
    RecursiveLock& operator=(const RecursiveLock&) = delete;

    void lock()
    {
        const uintptr_t me = ThreadRegister();
        if (Owner.load(std::memory_order_relaxed) == me) {
            Depth++;
            return;
        }
        Inner.lock();
        Owner.store(me, std::memory_order_relaxed);
        Depth = 1;
    }
    bool try_lock()
    {
        const uintptr_t me = ThreadRegister();
        if (Owner.load(std::memory_order_relaxed) == me) {
            Depth++;
            return true;
        }
        if (!Inner.try_lock())
            return false;
        Owner.store(me, std::memory_order_relaxed);
        Depth = 1;
        return true;
    }
    void unlock()
    {
        if (--Depth)
            return;
        Owner.store(0, std::memory_order_relaxed);
        Inner.unlock();
    }

private:
    Lock Inner;
    std::atomic<uintptr_t> Owner{0};
    int Depth = 0;
};

}

#else

#include <chrono>
#include <mutex>

namespace port {

using Clock = std::chrono::steady_clock;
using Lock = std::mutex;
using RecursiveLock = std::recursive_mutex;

}

#endif
