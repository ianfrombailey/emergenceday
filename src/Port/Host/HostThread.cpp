// threads, events and mutexes, and the waits on them.
#include <pthread.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <thread>

#include "BinkXdk.h"
#include "HostObjects.h"
#include "UnMisc.h"
#include "XeDrvXdk.h"

namespace host {

std::mutex& WaitLock()
{
    // never destroyed: threads may still wait while the program ends
    static auto& lock = *new std::mutex;
    return lock;
}
static std::condition_variable& WaitSignal()
{
    static auto& signal = *new std::condition_variable;
    return signal;
}
void WakeWaiters() { WaitSignal().notify_all(); }

static thread_local u32 GLastError;
u32 LastError() { return GLastError; }
void SetLastError(u32 error) { GLastError = error; }

void Release(HandleObject* object)
{
    bool last;
    {
        const std::lock_guard<std::mutex> lock(WaitLock());
        last = --object->References == 0;
    }
    if (last)
        delete object;
}

namespace {

struct Event final : HandleObject {
    bool ManualReset = false;
    bool Set = false;
    u32 Pulses = 0; // a manual event that was pulsed lets go of all that waited before
    bool IsSignaled() const override { return Set; }
    void Take() override
    {
        if (!ManualReset)
            Set = false;
    }
};

std::atomic<u32> GNextThreadId{1};
thread_local u32 GThreadId;
u32 CurrentThreadId()
{
    if (!GThreadId)
        GThreadId = GNextThreadId++;
    return GThreadId;
}

struct Mutex final : HandleObject {
    u32 Owner = 0;
    u32 Depth = 0;
    bool IsSignaled() const override { return Depth == 0 || Owner == CurrentThreadId(); }
    void Take() override
    {
        Owner = CurrentThreadId();
        Depth++;
    }
};

struct Thread final : HandleObject {
    u32 (*Start)(void*) = nullptr;
    void* Parameter = nullptr;
    u32 Id = 0;
    s32 SuspendCount = 0;
    bool Finished = false;
    bool IsSignaled() const override { return Finished; }
};
thread_local Thread* GCurrentThread;

void WaitWhileSuspended(std::unique_lock<std::mutex>& lock, const Thread* thread)
{
    WaitSignal().wait(lock, [thread] { return thread->SuspendCount == 0; });
}

void* ThreadMain(void* argument)
{
    Thread* const thread = static_cast<Thread*>(argument);
    GCurrentThread = thread;
    GThreadId = thread->Id;
    {
        std::unique_lock<std::mutex> lock(WaitLock());
        WaitWhileSuspended(lock, thread);
    }
    thread->Start(thread->Parameter);
    {
        const std::lock_guard<std::mutex> lock(WaitLock());
        thread->Finished = true;
    }
    WakeWaiters();
    Release(thread);
    return nullptr;
}

void* StartThread(u32 stackSize, u32 (*start)(void*), void* parameter, bool suspended, u32* threadId)
{
    // the console's stacks are too small for host code
    constexpr size_t SmallestStack = 4 << 20;
    Thread* const thread = new Thread;
    thread->Start = start;
    thread->Parameter = parameter;
    thread->Id = GNextThreadId++;
    thread->SuspendCount = suspended;
    thread->References = 2; // the handle and the running thread
    if (threadId)
        *threadId = thread->Id;
    pthread_attr_t attributes;
    pthread_attr_init(&attributes);
    pthread_attr_setstacksize(&attributes, std::max<size_t>((stackSize + 0xffff) & ~0xffffu, SmallestStack));
    pthread_attr_setdetachstate(&attributes, PTHREAD_CREATE_DETACHED);
    pthread_t made;
    const int result = pthread_create(&made, &attributes, &ThreadMain, thread);
    pthread_attr_destroy(&attributes);
    if (result) {
        delete thread;
        SetLastError(ErrorInvalidParameter);
        return nullptr;
    }
    return static_cast<HandleObject*>(thread);
}

void* MakeEvent(bool manualReset, bool initialState)
{
    Event* const event = new Event;
    event->ManualReset = manualReset;
    event->Set = initialState;
    return static_cast<HandleObject*>(event);
}

u32 WaitForObjects(u32 count, void* const* handles, bool waitAll, u32 milliseconds)
{
    constexpr u32 WaitFailed = 0xffffffff;
    const auto object = [handles](u32 i) { return static_cast<HandleObject*>(handles[i]); };
    for (u32 i = 0; i < count; i++)
        if (!As<HandleObject>(handles[i])) {
            SetLastError(ErrorInvalidHandle);
            return WaitFailed;
        }
    std::unique_lock<std::mutex> lock(WaitLock());
    if (GCurrentThread && GCurrentThread->SuspendCount)
        WaitWhileSuspended(lock, GCurrentThread);

    Event* const pulsed = count == 1 ? As<Event>(handles[0]) : nullptr;
    const u32 pulses = pulsed ? pulsed->Pulses : 0;
    u32 result = Xdk::WaitTimeout;
    const auto ready = [&] {
        if (pulsed && pulsed->ManualReset && pulsed->Pulses != pulses) {
            result = 0;
            return true;
        }
        if (waitAll) {
            for (u32 i = 0; i < count; i++)
                if (!object(i)->IsSignaled())
                    return false;
            for (u32 i = 0; i < count; i++)
                object(i)->Take();
            result = 0;
            return true;
        }
        for (u32 i = 0; i < count; i++)
            if (object(i)->IsSignaled()) {
                object(i)->Take();
                result = i;
                return true;
            }
        return false;
    };
    // the objects stay alive while somebody waits for them
    for (u32 i = 0; i < count; i++)
        object(i)->References++;
    if (milliseconds == Xdk::Infinite)
        WaitSignal().wait(lock, ready);
    else
        WaitSignal().wait_for(lock, std::chrono::milliseconds(milliseconds), ready);
    lock.unlock();
    for (u32 i = 0; i < count; i++)
        Release(object(i));
    return result;
}

}

void SignalEvent(void* handle)
{
    Event* const event = As<Event>(handle);
    if (!event)
        return;
    {
        const std::lock_guard<std::mutex> lock(WaitLock());
        event->Set = true;
    }
    WakeWaiters();
}

}

using namespace host;

void appSleep(DWORD milliseconds) { Xdk::Sleep(milliseconds); }

namespace Xdk {

u32 GetLastError() { return LastError(); }
void Sleep(u32 milliseconds)
{
    if (milliseconds)
        std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds));
    else
        std::this_thread::yield();
}

void* CreateEvent(bool manualReset, bool initialState, const char*) { return MakeEvent(manualReset, initialState); }
void* CreateEventA(void*, u32 manualReset, u32 initialState, const char*) { return MakeEvent(manualReset != 0, initialState != 0); }
u32 SetEvent(void* event)
{
    SignalEvent(event);
    return 1;
}
void ResetEvent(void* handle)
{
    const std::lock_guard<std::mutex> lock(WaitLock());
    if (Event* const event = As<Event>(handle))
        event->Set = false;
}
// lets go of what waits now. an event that resets itself keeps the signal until one thread took it, so it cannot be missed.
void PulseEvent(void* handle)
{
    {
        const std::lock_guard<std::mutex> lock(WaitLock());
        Event* const event = As<Event>(handle);
        if (!event)
            return;
        event->Pulses++;
        if (!event->ManualReset)
            event->Set = true;
    }
    WakeWaiters();
}

void* CreateMutexA(void*, u32 initialOwner, const char*)
{
    Mutex* const mutex = new Mutex;
    if (initialOwner)
        mutex->Take();
    return static_cast<HandleObject*>(mutex);
}
u32 ReleaseMutex(void* handle)
{
    {
        const std::lock_guard<std::mutex> lock(WaitLock());
        Mutex* const mutex = As<Mutex>(handle);
        if (!mutex || mutex->Depth == 0 || mutex->Owner != CurrentThreadId())
            return 0;
        mutex->Depth--;
    }
    WakeWaiters();
    return 1;
}

u32 CloseHandle(void* handle)
{
    HandleObject* const object = As<HandleObject>(handle);
    if (!object) {
        SetLastError(ErrorInvalidHandle);
        return 0;
    }
    Release(object);
    return 1;
}

u32 WaitForSingleObject(void* handle, u32 milliseconds) { return WaitForObjects(1, &handle, false, milliseconds); }
u32 WaitForMultipleObjects(u32 count, void* const* handles, bool waitAll, u32 milliseconds)
{
    return WaitForObjects(count, handles, waitAll, milliseconds);
}

void* CreateThread(u32 stackSize, u32 (*entry)(void*), void* parameter, u32& threadId)
{
    return StartThread(stackSize, entry, parameter, false, &threadId);
}
void* CreateThread(void*, u32 stackSize, u32 (*start)(void*), void* parameter, u32 flags, u32* threadId)
{
    constexpr u32 createSuspended = 4;
    return StartThread(stackSize, start, parameter, (flags & createSuspended) != 0, threadId);
}
// the host spreads the threads by itself
void SetThreadProcessor(void*, u32) {}
u32 XSetThreadProcessor(void*, u32 processor) { return processor; }
u32 SetThreadPriority(void*, s32) { return 1; }

// a thread stops itself at once, another one at its next wait: stopped anywhere it could hold a lock of the host
void SuspendThread(void* handle)
{
    Thread* const thread = As<Thread>(handle);
    if (!thread)
        return;
    std::unique_lock<std::mutex> lock(WaitLock());
    thread->SuspendCount++;
    if (thread == GCurrentThread)
        WaitWhileSuspended(lock, thread);
}
u32 ResumeThread(void* handle)
{
    Thread* const thread = As<Thread>(handle);
    if (!thread)
        return 0xffffffff;
    s32 before;
    {
        const std::lock_guard<std::mutex> lock(WaitLock());
        before = thread->SuspendCount;
        if (before > 0)
            thread->SuspendCount--;
    }
    WakeWaiters();
    return static_cast<u32>(before);
}

u32 KeTimeStampTickCount()
{
    static const auto start = std::chrono::steady_clock::now();
    return static_cast<u32>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count());
}

}
