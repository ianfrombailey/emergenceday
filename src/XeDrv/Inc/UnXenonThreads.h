// threads and what they wait on, over the kernel of the console. the game's own code uses the types of the standard library.
#pragma once

#include "PortLock.h"
#include "UnThreadPool.h"

#include <atomic>
#include <mutex>

class FXenonCriticalSection { // 0x20 bytes
public:
    virtual ~FXenonCriticalSection() = default;
    void Lock() { Section.lock(); }
    void Unlock() { Section.unlock(); }

private:
    port::RecursiveLock Section; // 0x04. the standard one leaves a kernel semaphore behind on the vita each time it goes
};

// 821061d0
class FXenonEvent {
public:
    virtual ~FXenonEvent();                                        // 0x00
    virtual UBOOL Create(UBOOL isManualReset, const TCHAR* name);  // 0x04
    virtual void Trigger();                                        // 0x08
    virtual void Reset();                                          // 0x0c
    virtual void Pulse();                                          // 0x10
    virtual UBOOL Wait(DWORD milliseconds);                        // 0x14, 1 when the event came in time

    // the event as a lock: only one of the waiting threads goes on
    void WaitForever();

private:
    void* Event = nullptr; // 0x04
};

// 821061f0
class FXenonSynchronizeFactory {
public:
    virtual FXenonCriticalSection* CreateCriticalSection();                                      // 0x00
    virtual FXenonEvent* CreateSynchEvent(UBOOL isManualReset = 0, const TCHAR* name = nullptr); // 0x04
    virtual void Destroy(FXenonEvent* event);                                                    // 0x08
    void Destroy(FXenonCriticalSection* section) { delete section; }
};
extern FXenonSynchronizeFactory* GSynchronizeFactory; // 82bfa358

// what a thread does
class FXenonRunnable {
public:
    virtual UBOOL Init() = 0;  // 0x00
    virtual DWORD Run() = 0;   // 0x04
    virtual void Stop() = 0;   // 0x08
    virtual void Exit() = 0;   // 0x0c
    virtual ~FXenonRunnable() = default; // 0x10
};

enum EXenonThreadPriority { TPri_Normal, TPri_AboveNormal, TPri_BelowNormal };

// 82106220
class FXenonRunnableThread { // 0x1c bytes
public:
    virtual void SetThreadPriority(EXenonThreadPriority priority);        // 0x00
    virtual void SetProcessor(DWORD processor);                           // 0x04
    virtual void Suspend(UBOOL shouldPause = 1);                          // 0x08
    // asks the thread to stop. 0 when it did not in time.
    virtual UBOOL Kill(UBOOL shouldWait = 0, DWORD maxWaitTime = 0);      // 0x0c
    virtual void WaitForCompletion();                                     // 0x10
    virtual DWORD GetThreadID() { return ThreadID; }                      // 0x14
    virtual ~FXenonRunnableThread() = default;

private:
    friend class FXenonThreadFactory;
    static u32 Entry(void* thread);
    DWORD Run();

    void* Thread = nullptr;                          // 0x04
    FXenonRunnable* Runnable = nullptr;              // 0x08
    UBOOL ShouldDeleteSelf = 0;                      // 0x0c
    UBOOL ShouldDeleteRunnable = 0;                  // 0x10
    EXenonThreadPriority Priority = TPri_Normal;     // 0x14
    DWORD ThreadID = 0;                              // 0x18
};

// 8210a284
class FXenonThreadFactory {
public:
    // a stack size of 0 is that of the caller
    virtual FXenonRunnableThread* CreateThread(FXenonRunnable* runnable, const TCHAR* name, UBOOL isAutoDeleteSelf = 0,
                                               UBOOL isAutoDeleteRunnable = 0, DWORD stackSize = 0,
                                               EXenonThreadPriority priority = TPri_Normal); // 0x00
    virtual void Destroy(FXenonRunnableThread* thread); // 0x04
};
extern FXenonThreadFactory* GThreadFactory; // 82bfa35c

class FXenonThreadPool;

// a thread of a pool, 821061fc
class FXenonQueuedThread { // 0x20 bytes
public:
    virtual ~FXenonQueuedThread();                                                                 // 0x00
    virtual UBOOL Create(FXenonThreadPool* pool, DWORD processorMask, DWORD stackSize = 0);        // 0x04
    virtual UBOOL KillThread(UBOOL shouldWait = 0, DWORD maxWaitTime = Forever, UBOOL shouldDeleteSelf = 0); // 0x08
    virtual void DoWork(FQueuedWork* work);                                                        // 0x0c

    static constexpr DWORD Forever = 0xffffffff;

private:
    static u32 Entry(void* thread); // 8243a718
    void ReleaseSynchronizers();

    FXenonEvent* DoWorkEvent = nullptr;                    // 0x04
    void* Thread = nullptr;                                // 0x08
    u32 ThreadID = 0;                                      // 0x0c
    std::atomic<INT> TimeToDie{0};                         // 0x10
    FQueuedWork* volatile QueuedWork = nullptr;            // 0x14
    FXenonCriticalSection* QueuedWorkSection = nullptr;    // 0x18
    FXenonThreadPool* OwningPool = nullptr;                // 0x1c
};

// where a thread goes when its work is done
class FXenonThreadPool {
public:
    virtual ~FXenonThreadPool() = default;
    virtual void ReturnToPool(FXenonQueuedThread* thread) = 0; // 0x10
};
