// threads, events and mutexes, and the waits on them.
#include <pthread.h>
#if defined(__vita__)
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#else
#include <condition_variable>
#include <thread>
#endif

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <mutex>

#include "BinkXdk.h"
#include "HostObjects.h"
#include "UnMisc.h"
#include "XeDrvXdk.h"

namespace host {

#if defined(__vita__)
void NoteThread(const char* name);
void NoteWait();
#endif

port::Lock& WaitLock()
{
    // never destroyed: threads may still wait while the program ends
    static auto& lock = *new port::Lock;
    return lock;
}

static thread_local u32 GLastError;
u32 LastError() { return GLastError; }
void SetLastError(u32 error) { GLastError = error; }

void Release(HandleObject* object)
{
    bool last;
    {
        const std::lock_guard<port::Lock> lock(WaitLock());
        last = --object->References == 0;
    }
    if (last)
        delete object;
}

namespace {

struct Event final : HandleObject {
    bool ManualReset = false;
    bool Set = false;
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
// the thread the objects are asked for: a waiting one gets its objects from the thread that signals them
u32 GAskingThread;

// what one waiting thread sleeps on
class Sleeper {
public:
#if defined(__vita__)
    Sleeper() : Id(port::park::TakeSema()) {}
    ~Sleeper() { port::park::GiveSema(Id); }
    void Wake()
    {
        if (Id > 0)
            sceKernelSignalSema(Id, 1);
    }
    // may return early. with no semaphore, or one the kernel refuses, it is a look every half millisecond
    void Sleep(u32 milliseconds)
    {
        host::NoteWait();
        constexpr u32 longest = 1000000; // the kernel's time is 32 bits of microseconds
        SceUInt time = std::min(milliseconds, longest) * 1000;
        constexpr int timedOut = static_cast<int>(0x80028005);
        const int result = Id > 0 ? sceKernelWaitSema(Id, 1, milliseconds == Xdk::Infinite ? nullptr : &time) : -1;
        if (result < 0 && result != timedOut)
            sceKernelDelayThread(500);
    }

private:
    SceUID Id;
#else
    void Wake()
    {
        const std::lock_guard<std::mutex> lock(Mutex);
        Woken = true;
        Signal.notify_one();
    }
    void Sleep(u32 milliseconds)
    {
        std::unique_lock<std::mutex> lock(Mutex);
        if (milliseconds == Xdk::Infinite)
            Signal.wait(lock, [this] { return Woken; });
        else
            Signal.wait_for(lock, std::chrono::milliseconds(milliseconds), [this] { return Woken; });
    }

private:
    std::mutex Mutex;
    std::condition_variable Signal;
    bool Woken = false;
#endif
};

struct Waiter {
    HandleObject* const* Objects;
    u32 Count;
    bool All;
    u32 Thread;
    u32 Result = 0;
    bool Done = false;
    Sleeper Signal;
    Waiter* Next = nullptr;

    bool Has(const HandleObject* object) const { return std::find(Objects, Objects + Count, object) != Objects + Count; }
    // takes the objects if it can have them
    bool Try()
    {
        GAskingThread = Thread;
        const auto signaled = [](const HandleObject* object) { return object->IsSignaled(); };
        if (All) {
            if (!std::all_of(Objects, Objects + Count, signaled))
                return false;
            std::for_each(Objects, Objects + Count, [](HandleObject* object) { object->Take(); });
        } else {
            HandleObject* const* const found = std::find_if(Objects, Objects + Count, signaled);
            if (found == Objects + Count)
                return false;
            (*found)->Take();
            Result = static_cast<u32>(found - Objects);
        }
        return Done = true;
    }
};
Waiter* GFirstWaiter; // the longest waiting one first

void Leave(const Waiter* waiter)
{
    Waiter** link = &GFirstWaiter;
    while (*link && *link != waiter)
        link = &(*link)->Next;
    if (*link)
        *link = waiter->Next;
}

struct Mutex final : HandleObject {
    u32 Owner = 0;
    u32 Depth = 0;
    bool IsSignaled() const override { return Depth == 0 || Owner == GAskingThread; }
    void Take() override
    {
        Owner = GAskingThread;
        Depth++;
    }
};

// open while the thread is not suspended
struct Gate final : HandleObject {
    s32 SuspendCount = 0;
    bool IsSignaled() const override { return SuspendCount == 0; }
};
struct Thread final : HandleObject {
    u32 (*Start)(void*) = nullptr;
    void* Parameter = nullptr;
    u32 Id = 0;
    std::atomic<uintptr_t> System{0}; // the kernel's id, 0 until it runs
    std::atomic<s32> Priority{0};
    Gate Running;
    bool Finished = false;
    bool IsSignaled() const override { return Finished; }
};
thread_local Thread* GCurrentThread;

constexpr u32 WaitFailed = 0xffffffff;

// the objects are kept alive by the caller
u32 Wait(std::unique_lock<port::Lock>& lock, HandleObject* const* objects, u32 count, bool all, u32 milliseconds)
{
    Waiter waiter{objects, count, all, CurrentThreadId()};
    if (waiter.Try())
        return waiter.Result;
    if (!milliseconds)
        return Xdk::WaitTimeout;
    Waiter** last = &GFirstWaiter;
    while (*last)
        last = &(*last)->Next;
    *last = &waiter;
    using Clock = std::chrono::steady_clock;
    const Clock::time_point start = Clock::now();
    u32 left = milliseconds;
    while (!waiter.Done && left) {
        lock.unlock();
        waiter.Signal.Sleep(left);
        lock.lock();
        if (milliseconds != Xdk::Infinite) {
            const auto gone = std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - start).count();
            left = gone < milliseconds ? milliseconds - static_cast<u32>(gone) : 0;
        }
    }
    if (waiter.Done)
        return waiter.Result;
    Leave(&waiter);
    return Xdk::WaitTimeout;
}

void WaitWhileSuspended(std::unique_lock<port::Lock>& lock, Thread* thread)
{
    HandleObject* const gate = &thread->Running;
    Wait(lock, &gate, 1, false, Xdk::Infinite);
}

#if defined(__vita__)
// which thread goes first when more want to run than there are cores, lower first. the sound's own threads are set where they
// are made
void ApplyPriority(uintptr_t system, s32 priority)
{
    const int value = priority >= 15 ? 144 : priority > 0 ? 158 : priority == 0 ? 160 : priority == -1 ? 164 : 172;
    sceKernelChangeThreadPriority(static_cast<SceUID>(system), value);
}
#endif

void* ThreadMain(void* argument)
{
    Thread* const thread = static_cast<Thread*>(argument);
    GCurrentThread = thread;
    GThreadId = thread->Id;
#if defined(__vita__)
    char name[32];
    std::snprintf(name, sizeof(name), "game %u at %08x", static_cast<unsigned>(thread->Id), static_cast<unsigned>(reinterpret_cast<uintptr_t>(thread->Start)));
    NoteThread(name);
    thread->System = static_cast<uintptr_t>(sceKernelGetThreadId());
    ApplyPriority(thread->System, thread->Priority);
#endif
    {
        std::unique_lock<port::Lock> lock(WaitLock());
        WaitWhileSuspended(lock, thread);
    }
    thread->Start(thread->Parameter);
    {
        const std::lock_guard<port::Lock> lock(WaitLock());
        thread->Finished = true;
        thread->System = 0;
        WakeWaiters(thread);
    }
    Release(thread);
    return nullptr;
}

void* StartThread(u32 stackSize, u32 (*start)(void*), void* parameter, bool suspended, u32* threadId)
{
    // the console's stacks are too small for host code. on the vita they are real memory
#if defined(__vita__)
    constexpr size_t smallestStack = 256 << 10;
#else
    constexpr size_t smallestStack = 4 << 20;
#endif
    Thread* const thread = new Thread;
    thread->Start = start;
    thread->Parameter = parameter;
    thread->Id = GNextThreadId++;
    thread->Running.SuspendCount = suspended;
    thread->References = 2; // the handle and the running thread
    if (threadId)
        *threadId = thread->Id;
    pthread_attr_t attributes;
    pthread_attr_init(&attributes);
    pthread_attr_setstacksize(&attributes, std::max<size_t>((stackSize + 0xffff) & ~0xffffu, smallestStack));
    pthread_attr_setdetachstate(&attributes, PTHREAD_CREATE_DETACHED);
    pthread_t made;
    const int result = pthread_create(&made, &attributes, &ThreadMain, thread);
    pthread_attr_destroy(&attributes);
    if (result) {
        std::fprintf(stderr, "no thread could be made (%d)\n", result);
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
    constexpr u32 mostObjects = 64;
    HandleObject* objects[mostObjects];
    if (!count || count > mostObjects) {
        SetLastError(ErrorInvalidParameter);
        return WaitFailed;
    }
    for (u32 i = 0; i < count; i++) {
        objects[i] = As<HandleObject>(handles[i]);
        if (!objects[i]) {
            SetLastError(ErrorInvalidHandle);
            return WaitFailed;
        }
    }
    u32 result;
    {
        std::unique_lock<port::Lock> lock(WaitLock());
        if (GCurrentThread && GCurrentThread->Running.SuspendCount)
            WaitWhileSuspended(lock, GCurrentThread);
        // the objects stay alive while somebody waits for them
        for (u32 i = 0; i < count; i++)
            objects[i]->References++;
        result = Wait(lock, objects, count, waitAll, milliseconds);
    }
    for (u32 i = 0; i < count; i++)
        Release(objects[i]);
    return result;
}

}

void WakeWaiters(HandleObject* object)
{
    for (Waiter** link = &GFirstWaiter; *link;) {
        Waiter* const waiter = *link;
        if (!waiter->Has(object) || !waiter->Try()) {
            link = &waiter->Next;
            continue;
        }
        *link = waiter->Next;
        waiter->Signal.Wake();
    }
}

void SignalEvent(void* handle)
{
    Event* const event = As<Event>(handle);
    if (!event)
        return;
    const std::lock_guard<port::Lock> lock(WaitLock());
    event->Set = true;
    WakeWaiters(event);
}

}

using namespace host;

void appSleep(DWORD milliseconds) { Xdk::Sleep(milliseconds); }

namespace Xdk {

u32 GetLastError() { return LastError(); }
void Sleep(u32 milliseconds)
{
#if defined(__vita__)
    // a delay of 0 lets only threads of the same priority run
    sceKernelDelayThread(milliseconds ? milliseconds * 1000 : 50);
#else
    if (milliseconds)
        std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds));
    else
        std::this_thread::yield();
#endif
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
    const std::lock_guard<port::Lock> lock(WaitLock());
    if (Event* const event = As<Event>(handle))
        event->Set = false;
}
// lets go of what waits now. an event that resets itself keeps the signal until one thread took it, so it cannot be missed.
void PulseEvent(void* handle)
{
    Event* const event = As<Event>(handle);
    if (!event)
        return;
    const std::lock_guard<port::Lock> lock(WaitLock());
    const bool wasSet = event->Set;
    event->Set = true;
    WakeWaiters(event);
    if (event->ManualReset && !wasSet)
        event->Set = false;
}

void* CreateMutexA(void*, u32 initialOwner, const char*)
{
    Mutex* const mutex = new Mutex;
    if (initialOwner) {
        mutex->Owner = CurrentThreadId();
        mutex->Depth = 1;
    }
    return static_cast<HandleObject*>(mutex);
}
u32 ReleaseMutex(void* handle)
{
    Mutex* const mutex = As<Mutex>(handle);
    const u32 self = CurrentThreadId();
    const std::lock_guard<port::Lock> lock(WaitLock());
    if (!mutex || mutex->Depth == 0 || mutex->Owner != self)
        return 0;
    if (--mutex->Depth == 0)
        WakeWaiters(mutex);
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
u32 SetThreadPriority(void* handle, s32 priority)
{
#if defined(__vita__)
    Thread* const thread = As<Thread>(handle);
    if (!thread)
        return 0;
    // (one that does not run yet sets it at its start)
    thread->Priority = priority;
    if (const uintptr_t system = thread->System)
        ApplyPriority(system, priority);
#endif
    return 1;
}

// a thread stops itself at once, another one at its next wait: stopped anywhere it could hold a lock of the host
void SuspendThread(void* handle)
{
    Thread* const thread = As<Thread>(handle);
    if (!thread)
        return;
    std::unique_lock<port::Lock> lock(WaitLock());
    thread->Running.SuspendCount++;
    if (thread == GCurrentThread)
        WaitWhileSuspended(lock, thread);
}
u32 ResumeThread(void* handle)
{
    Thread* const thread = As<Thread>(handle);
    if (!thread)
        return WaitFailed;
    const std::lock_guard<port::Lock> lock(WaitLock());
    const s32 before = thread->Running.SuspendCount;
    if (before > 0 && --thread->Running.SuspendCount == 0)
        WakeWaiters(&thread->Running);
    return static_cast<u32>(before);
}

u32 KeTimeStampTickCount()
{
    static const auto start = std::chrono::steady_clock::now();
    return static_cast<u32>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count());
}

}
