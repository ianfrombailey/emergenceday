// the lock that guards api calls against a running simulation, and the user's object names.
#pragma once

#include "Decomp.h"
#include "PortLock.h"

#include <atomic>
#include <mutex>
#include <thread>

class NpSceneLock
{
public:
    // false when another thread holds the lock. the owner may lock again.
    bool TryLock();
    void Lock();
    void Unlock();

private:
    port::RecursiveLock Mutex;
    std::atomic<u32> Acquired{0};
    std::atomic<std::thread::id> Owner{};
};

// tries the lock and releases it at the end of the scope.
class NpWriteScope
{
public:
    explicit NpWriteScope(NpSceneLock* lock) : Held(lock->TryLock() ? lock : nullptr) {}
    ~NpWriteScope()
    {
        if (Held)
            Held->Unlock();
    }
    NpWriteScope(const NpWriteScope&) = delete;
    NpWriteScope& operator=(const NpWriteScope&) = delete;

    explicit operator bool() const { return Held != nullptr; }

private:
    NpSceneLock* Held;
};

// a null name removes the entry.
bool NpSetObjectName(const void* object, const char* name);
const char* NpGetObjectName(const void* object);
void NpForgetObjectNames();
