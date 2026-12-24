#include "UnXenonThreads.h"

#include "UnMisc.h"
#include "XeDrvXdk.h"

FXenonSynchronizeFactory* GSynchronizeFactory;
FXenonThreadFactory* GThreadFactory;

// 8243a3e0
FXenonEvent::~FXenonEvent()
{
    if (Event)
        Xdk::CloseHandle(Event);
}
// 8243a468
UBOOL FXenonEvent::Create(UBOOL isManualReset, const TCHAR* name)
{
    char ansi[128] = {};
    if (name)
        for (INT i = 0; name[i] && i < 127; i++)
            ansi[i] = static_cast<char>(name[i]);
    Event = Xdk::CreateEvent(isManualReset != 0, false, name ? ansi : nullptr);
    return Event != nullptr;
}
// 8243a4f8
void FXenonEvent::Trigger() { Xdk::SetEvent(Event); }
// 8243a500
void FXenonEvent::Reset() { Xdk::ResetEvent(Event); }
// 8243a508
void FXenonEvent::Pulse() { Xdk::PulseEvent(Event); }
// 8243a510
UBOOL FXenonEvent::Wait(DWORD milliseconds) { return Xdk::WaitForSingleObject(Event, milliseconds) == 0; }
// 8243a458
void FXenonEvent::WaitForever() { Xdk::WaitForSingleObject(Event, Xdk::Infinite); }

// 8243a540
FXenonCriticalSection* FXenonSynchronizeFactory::CreateCriticalSection() { return new FXenonCriticalSection; }
// 8243a5b0
FXenonEvent* FXenonSynchronizeFactory::CreateSynchEvent(UBOOL isManualReset, const TCHAR* name)
{
    FXenonEvent* event = new FXenonEvent;
    if (!event->Create(isManualReset, name)) {
        delete event;
        event = nullptr;
    }
    return event;
}
// 8243a640
void FXenonSynchronizeFactory::Destroy(FXenonEvent* event) { delete event; }

// 8243ae90: the one above normal is one step up, the one below one step down
void FXenonRunnableThread::SetThreadPriority(EXenonThreadPriority priority)
{
    if (priority == Priority)
        return;
    Priority = priority;
    Xdk::SetThreadPriority(Thread, priority == TPri_AboveNormal ? 1 : priority == TPri_BelowNormal ? -1 : 0);
}
// 8243aed0
void FXenonRunnableThread::SetProcessor(DWORD processor) { Xdk::SetThreadProcessor(Thread, processor); }
// 8243acb0
void FXenonRunnableThread::Suspend(UBOOL shouldPause)
{
    if (shouldPause == 1)
        Xdk::SuspendThread(Thread);
    else
        Xdk::ResumeThread(Thread);
}
// 8243acc8
UBOOL FXenonRunnableThread::Kill(UBOOL shouldWait, DWORD maxWaitTime)
{
    UBOOL didExit = 1;
    Runnable->Stop();
    if (shouldWait == 1 && Xdk::WaitForSingleObject(Thread, maxWaitTime) == Xdk::WaitTimeout) {
        // the console cannot end a thread from outside, it only stands still
        Xdk::SuspendThread(Thread);
        didExit = 0;
    }
    Xdk::CloseHandle(Thread);
    Thread = nullptr;
    if (ShouldDeleteRunnable == 1) {
        delete Runnable;
        Runnable = nullptr;
    }
    if (ShouldDeleteSelf == 1)
        GThreadFactory->Destroy(this);
    return didExit;
}
// 8243a458
void FXenonRunnableThread::WaitForCompletion() { Xdk::WaitForSingleObject(Thread, Xdk::Infinite); }

// 8243ad98
u32 FXenonRunnableThread::Entry(void* thread) { return static_cast<FXenonRunnableThread*>(thread)->Run(); }
// 8243ada0
DWORD FXenonRunnableThread::Run()
{
    DWORD exitCode = 1;
    if (Priority != TPri_Normal)
        SetThreadPriority(Priority);
    if (Runnable->Init() == 1) {
        exitCode = Runnable->Run();
        Runnable->Exit();
    }
    if (ShouldDeleteRunnable == 1) {
        delete Runnable;
        Runnable = nullptr;
    }
    if (ShouldDeleteSelf == 1) {
        Xdk::CloseHandle(Thread);
        Thread = nullptr;
        GThreadFactory->Destroy(this);
    }
    return exitCode;
}

// 8243aed8: the name was only for a debugger
FXenonRunnableThread* FXenonThreadFactory::CreateThread(FXenonRunnable* runnable, const TCHAR*, UBOOL isAutoDeleteSelf, UBOOL isAutoDeleteRunnable,
                                                        DWORD stackSize, EXenonThreadPriority priority)
{
    FXenonRunnableThread* const thread = new FXenonRunnableThread;
    thread->Runnable = runnable;
    thread->Priority = priority;
    thread->ShouldDeleteSelf = isAutoDeleteSelf;
    thread->ShouldDeleteRunnable = isAutoDeleteRunnable;
    u32 threadId = 0;
    thread->Thread = Xdk::CreateThread(stackSize, &FXenonRunnableThread::Entry, thread, threadId);
    thread->ThreadID = threadId;
    if (!thread->Thread) {
        if (isAutoDeleteRunnable == 1)
            delete runnable;
        thread->Runnable = nullptr;
        Destroy(thread);
        return nullptr;
    }
    Xdk::Sleep(1); // lets the new thread start
    return thread;
}
// 82333350
void FXenonThreadFactory::Destroy(FXenonRunnableThread* thread) { delete thread; }

// 8243a668, 8243a6b8
FXenonQueuedThread::~FXenonQueuedThread()
{
    if (Thread)
        FXenonQueuedThread::KillThread(1, Forever, 0);
}
void FXenonQueuedThread::ReleaseSynchronizers()
{
    if (DoWorkEvent)
        GSynchronizeFactory->Destroy(DoWorkEvent);
    DoWorkEvent = nullptr;
    if (QueuedWorkSection)
        GSynchronizeFactory->Destroy(QueuedWorkSection);
    QueuedWorkSection = nullptr;
}
// 8243a7e0
UBOOL FXenonQueuedThread::Create(FXenonThreadPool* pool, DWORD processorMask, DWORD stackSize)
{
    OwningPool = pool;
    DoWorkEvent = GSynchronizeFactory->CreateSynchEvent();
    QueuedWorkSection = GSynchronizeFactory->CreateCriticalSection();
    if (DoWorkEvent && QueuedWorkSection)
        Thread = Xdk::CreateThread(stackSize, &FXenonQueuedThread::Entry, this, ThreadID);
    if (Thread && processorMask) {
        // the processor of the lowest bit
        DWORD processor = 0;
        for (DWORD bit = 1; !(bit & processorMask) && bit < 0x40; bit *= 2)
            processor++;
        Xdk::SetThreadProcessor(Thread, processor);
    }
    if (!Thread) {
        OwningPool = nullptr;
        ReleaseSynchronizers();
    } else {
        Xdk::Sleep(1); // lets the new thread start
    }
    return Thread != nullptr;
}
// 8243a718
u32 FXenonQueuedThread::Entry(void* parameter)
{
    FXenonQueuedThread& thread = *static_cast<FXenonQueuedThread*>(parameter);
    while (!thread.TimeToDie) {
        thread.DoWorkEvent->Wait(Forever);
        thread.QueuedWorkSection->Lock();
        if (thread.QueuedWork) {
            thread.QueuedWork->DoWork();
            thread.QueuedWork->Dispose();
            thread.QueuedWork = nullptr;
        }
        thread.QueuedWorkSection->Unlock();
        if (!thread.TimeToDie)
            thread.OwningPool->ReturnToPool(&thread);
    }
    return 0;
}
// 8243a940
UBOOL FXenonQueuedThread::KillThread(UBOOL shouldWait, DWORD maxWaitTime, UBOOL shouldDeleteSelf)
{
    UBOOL didExit = 1;
    TimeToDie = 1;
    DoWorkEvent->Trigger();
    if (shouldWait == 1 && Xdk::WaitForSingleObject(Thread, maxWaitTime) == Xdk::WaitTimeout) {
        Xdk::SuspendThread(Thread);
        didExit = 0;
    }
    Xdk::CloseHandle(Thread);
    Thread = nullptr;
    ReleaseSynchronizers();
    TimeToDie = 0;
    if (shouldDeleteSelf)
        delete this;
    return didExit;
}
// 8243aa38
void FXenonQueuedThread::DoWork(FQueuedWork* work)
{
    QueuedWorkSection->Lock();
    QueuedWork = work;
    QueuedWorkSection->Unlock();
    DoWorkEvent->Trigger();
}
