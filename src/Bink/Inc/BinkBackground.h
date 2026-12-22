// the bink background threads: each runs the work of its users, the most urgent one first.
#pragma once

#include "Decomp.h"

struct BINKTHREADUSER
{
    // the urgency of the user's work in this pass, 0 for none
    using PriorityFunction = u32 (*)(BINKTHREADUSER* user, u32 pass);
    using WorkFunction = void (*)(BINKTHREADUSER* user, u32 pass);

    BINKTHREADUSER* Next;       // 0x0
    void* Mutex;                // 0x4
    BINKTHREADUSER* NextReady;  // 0x8
    u32 Priority;               // 0xc
    PriorityFunction GetPriority;  // 0x10
    WorkFunction Work;             // 0x14
};

enum BINKTHREADSTATE : s32
{
    BINKTHREAD_CREATED = 0,
    BINKTHREAD_RUNNING = 1,
    BINKTHREAD_PAUSED = 2,
    BINKTHREAD_EXITING = 3,
    BINKTHREAD_PAUSING = 4,
};

struct BINKTHREAD
{
    volatile s32 State;     // 0x0
    u32 Interval;           // 0x4: milliseconds between two passes
    void* ExitEvent;        // 0x8
    void* Thread;           // 0xc
    u32 ThreadId;           // 0x10
    void* Mutex;            // 0x14
    BINKTHREADUSER* Users;  // 0x18
    u32 Pass;               // 0x1c
    s32 UserCount;          // 0x20
};

// 82aeb440: a suspended thread with this many passes a second
BINKTHREAD* BinkThreadCreate(s32 rate);
// 82aeb6c8
void BinkThreadResume(BINKTHREAD* thread);
// 82aeb538
void BinkThreadAddUser(BINKTHREAD* thread, BINKTHREADUSER* user, BINKTHREADUSER::PriorityFunction priority, BINKTHREADUSER::WorkFunction work);
// 82aeb950: removes the users; with destroy the threads left without one end (bit 0: first, bit 1: second)
s32 BinkThreadRemoveUsers(BINKTHREAD* first, BINKTHREADUSER* firstUser, BINKTHREAD* second, BINKTHREADUSER* secondUser, u32 destroy);

// 82aeb748: true when the user's lock was free
bool BinkThreadTryLock(BINKTHREAD* thread, BINKTHREADUSER* user);
// 82aeb7a0
void BinkThreadLock(BINKTHREAD* thread, BINKTHREADUSER* user);
// 82aeb7c0
void BinkThreadLockBoth(BINKTHREAD* first, BINKTHREADUSER* firstUser, BINKTHREAD* second, BINKTHREADUSER* secondUser);
// 82aeb7d0
void BinkThreadUnlock(BINKTHREAD* thread, BINKTHREADUSER* user);
// 82aeb8a8
void BinkThreadYield();
// 82aebb68: milliseconds since the first call, never going back
u32 BinkTimerRead();
