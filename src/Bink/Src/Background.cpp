#include "PortThread.h"
#include "BinkBackground.h"

#include "RadMemory.h"
#include "BinkXdk.h"

using namespace Xdk;

namespace
{
constexpr u32 kInfinite = 0xffffffff;
constexpr u32 kMaximumWaitObjects = 16;

u32 gTimerStart;  // 82c1f460
u32 gTimerLast;   // 82c1f464

// 82aeb100
bool RemoveUser(BINKTHREAD* thread, BINKTHREADUSER* user)
{
    if (!thread)
        return false;
    for (BINKTHREADUSER** link = &thread->Users; *link; link = &(*link)->Next)
    {
        if (*link == user)
        {
            *link = user->Next;
            return true;
        }
    }
    return false;
}

// 82aeb168: waits for both handles without holding one while the other blocks the owner
void WaitForBoth(void* first, void* second)
{
    if (!first)
    {
        if (second)
            WaitForSingleObject(second, kInfinite);
        return;
    }
    if (!second)
    {
        WaitForSingleObject(first, kInfinite);
        return;
    }
    void* handles[2] = {first, second};
    const u32 ready = WaitForMultipleObjects(2, handles, false, kInfinite);
    if (ready == 0)
        WaitForSingleObject(second, kInfinite);
    else if (ready == 1)
        WaitForSingleObject(first, kInfinite);
}

// 82aeb210: one pass, until no user has work left
void RunPass(BINKTHREAD* thread)
{
    ++thread->Pass;
    for (;;)
    {
        BINKTHREADUSER* ready = nullptr;
        for (BINKTHREADUSER* user = thread->Users; user; user = user->Next)
        {
            if (thread->State != BINKTHREAD_RUNNING)
                return;
            const u32 priority = user->GetPriority(user, thread->Pass);
            user->Priority = priority;
            if (priority == 0)
                continue;
            if (!ready || priority >= ready->Priority)
            {
                user->NextReady = ready;
                ready = user;
                continue;
            }
            BINKTHREADUSER* before = ready;
            while (before->NextReady && before->NextReady->Priority > priority)
                before = before->NextReady;
            user->NextReady = before->NextReady;
            before->NextReady = user;
        }
        if (!ready)
            return;

        void* mutexes[kMaximumWaitObjects];
        BINKTHREADUSER* users[kMaximumWaitObjects];
        u32 count = 0;
        for (; ready && count < kMaximumWaitObjects; ready = ready->NextReady)
        {
            mutexes[count] = ready->Mutex;
            users[count++] = ready;
        }
        const u32 index = WaitForMultipleObjects(count, mutexes, false, 1);
        if (index < count)
        {
            users[index]->Work(users[index], thread->Pass);
            ReleaseMutex(mutexes[index]);
        }
    }
}

// 82aeb398
u32 ThreadMain(void* parameter)
{
#if defined(__vita__)
    port::SetThread("movie files", port::MoviePriority);
#endif
    BINKTHREAD* thread = static_cast<BINKTHREAD*>(parameter);
    while (WaitForSingleObject(thread->ExitEvent, thread->Interval) != 0)
    {
        WaitForSingleObject(thread->Mutex, kInfinite);
        if (thread->State == BINKTHREAD_RUNNING)
        {
            if (thread->Users)
                RunPass(thread);
        }
        else if (thread->State == BINKTHREAD_EXITING)
        {
            ReleaseMutex(thread->Mutex);
            return 0;
        }
        ReleaseMutex(thread->Mutex);
    }
    return 0;
}

// 82aeb5a8
void SignalExit(BINKTHREAD* thread)
{
    const s32 state = thread->State;
    SetEvent(thread->ExitEvent);
    thread->State = BINKTHREAD_EXITING;
    SetThreadPriority(thread->Thread, 15);
    if (state == BINKTHREAD_CREATED)
        ResumeThread(thread->Thread);
    else if (state == BINKTHREAD_PAUSED)
        ReleaseMutex(thread->Mutex);
}

// 82aeb620: holds the mutex of each thread
void PauseBoth(BINKTHREAD* first, BINKTHREAD* second)
{
    if (first)
        first->State = BINKTHREAD_PAUSING;
    if (second)
        second->State = BINKTHREAD_PAUSING;
    if (first && second)
        WaitForBoth(first->Mutex, second->Mutex);
    else if (first || second)
        WaitForSingleObject((first ? first : second)->Mutex, kInfinite);
    if (first)
        first->State = BINKTHREAD_PAUSED;
    if (second)
        second->State = BINKTHREAD_PAUSED;
}

void FreeThread(BINKTHREAD* thread)
{
    CloseHandle(thread->Mutex);
    CloseHandle(thread->Thread);
    CloseHandle(thread->ExitEvent);
    RadFree(thread);
}

// 82aeb6f0
void Destroy(BINKTHREAD* thread)
{
    SignalExit(thread);
    WaitForSingleObject(thread->Thread, kInfinite);
    FreeThread(thread);
}

// 82aeb7f0
void DestroyBoth(BINKTHREAD* first, BINKTHREAD* second)
{
    if (first && second)
    {
        SignalExit(first);
        SignalExit(second);
        WaitForBoth(first->Thread, second->Thread);
        FreeThread(first);
        FreeThread(second);
    }
    else if (first || second)
    {
        Destroy(first ? first : second);
    }
}

void CloseUserMutex(BINKTHREADUSER* user)
{
    CloseHandle(user->Mutex);
    user->Mutex = nullptr;
}

// 82aeb8b0: 1 when the thread ended
s32 ReleaseUser(BINKTHREAD* thread, BINKTHREADUSER* user, u32 destroy)
{
    s32 ended = 0;
    --thread->UserCount;
    if ((destroy & 1) == 0 || thread->Users)
    {
        // waits for the pass that may still use the user
        thread->State = BINKTHREAD_PAUSING;
        WaitForSingleObject(thread->Mutex, kInfinite);
        thread->State = BINKTHREAD_RUNNING;
        ReleaseMutex(thread->Mutex);
    }
    else
    {
        Destroy(thread);
        ended = 1;
    }
    CloseUserMutex(user);
    return ended;
}

// ends one thread while the other is held, then lets that one run on
void DestroyFirst(BINKTHREAD* ending, BINKTHREAD* running)
{
    SignalExit(ending);
    running->State = BINKTHREAD_PAUSING;
    WaitForBoth(ending->Thread, running->Mutex);
    FreeThread(ending);
    running->State = BINKTHREAD_RUNNING;
    ReleaseMutex(running->Mutex);
}
}  // namespace

BINKTHREAD* BinkThreadCreate(s32 rate)
{
    BINKTHREAD* thread = static_cast<BINKTHREAD*>(RadMalloc(sizeof(BINKTHREAD)));
    if (!thread)
        return nullptr;
    if (rate < 0)
        rate = -rate;
    thread->Pass = 1;
    thread->State = BINKTHREAD_CREATED;
    thread->Interval = 1000 / rate;
    thread->Users = nullptr;
    thread->UserCount = 0;
    thread->Thread = CreateThread(nullptr, 0x8000, ThreadMain, thread, 4, &thread->ThreadId);
    XSetThreadProcessor(thread->Thread, 5);
    if (!thread->Thread)
    {
        RadFree(thread);
        return nullptr;
    }
    thread->Mutex = CreateMutexA(nullptr, 0, nullptr);
    thread->ExitEvent = CreateEventA(nullptr, 0, 0, nullptr);
    return thread;
}

void BinkThreadResume(BINKTHREAD* thread)
{
    const s32 state = thread->State;
    thread->State = BINKTHREAD_RUNNING;
    if (state == BINKTHREAD_CREATED)
        ResumeThread(thread->Thread);
    else
        ReleaseMutex(thread->Mutex);
}

void BinkThreadAddUser(BINKTHREAD* thread, BINKTHREADUSER* user, BINKTHREADUSER::PriorityFunction priority, BINKTHREADUSER::WorkFunction work)
{
    user->Work = work;
    user->GetPriority = priority;
    user->Mutex = CreateMutexA(nullptr, 0, nullptr);
    user->Next = thread->Users;
    thread->Users = user;
    ++thread->UserCount;
}

s32 BinkThreadRemoveUsers(BINKTHREAD* first, BINKTHREADUSER* firstUser, BINKTHREAD* second, BINKTHREADUSER* secondUser, u32 destroy)
{
    const bool firstRemoved = RemoveUser(first, firstUser);
    const bool secondRemoved = RemoveUser(second, secondUser);
    if (!firstRemoved && !secondRemoved)
        return 0;
    if (!secondRemoved)
        return ReleaseUser(first, firstUser, destroy);
    if (!firstRemoved)
        return ReleaseUser(second, secondUser, destroy) << 1;

    --first->UserCount;
    --second->UserCount;
    s32 ended = 0;
    if ((destroy & 1) && !first->Users && !second->Users)
    {
        DestroyBoth(first, second);
        ended = 3;
    }
    else if ((destroy & 1) && !first->Users)
    {
        DestroyFirst(first, second);
        ended = 1;
    }
    else if ((destroy & 1) && !second->Users)
    {
        DestroyFirst(second, first);
        ended = 2;
    }
    else
    {
        PauseBoth(first, second);
        BinkThreadResume(first);
        BinkThreadResume(second);
    }
    CloseUserMutex(firstUser);
    CloseUserMutex(secondUser);
    return ended;
}

bool BinkThreadTryLock(BINKTHREAD* thread, BINKTHREADUSER* user)
{
    return !user || !user->Mutex || WaitForSingleObject(user->Mutex, 0) == 0;
}

void BinkThreadLock(BINKTHREAD* thread, BINKTHREADUSER* user)
{
    if (user && user->Mutex)
        WaitForSingleObject(user->Mutex, kInfinite);
}

void BinkThreadLockBoth(BINKTHREAD* first, BINKTHREADUSER* firstUser, BINKTHREAD* second, BINKTHREADUSER* secondUser)
{
    WaitForBoth(firstUser->Mutex, secondUser->Mutex);
}

void BinkThreadUnlock(BINKTHREAD* thread, BINKTHREADUSER* user)
{
    if (user && user->Mutex)
        ReleaseMutex(user->Mutex);
}

void BinkThreadYield()
{
    Sleep(0);
}

u32 BinkTimerRead()
{
    const u32 now = KeTimeStampTickCount();
    if (gTimerStart == 0)
        gTimerStart = now;
    const u32 time = now - gTimerStart;
    // a small step back (another processor's count) keeps the last time
    if (time - gTimerLast < 0xc0000001)
        gTimerLast = time;
    return gTimerLast;
}
