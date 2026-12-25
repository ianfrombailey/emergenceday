// threads that wait for work.
#include "UnThreadPool.h"
#include "PortThread.h"

FQueuedThreadPoolThreads::~FQueuedThreadPoolThreads() { Destroy(); }

void FQueuedThreadPoolThreads::Create(DWORD threadCount)
{
    for (DWORD i = 0; i < threadCount; i++)
        Threads.emplace_back([this] { Run(); });
}

void FQueuedThreadPoolThreads::Destroy()
{
    {
        const std::lock_guard<std::mutex> lock(Mutex);
        for (INT i = 0; i < QueuedWork.Num(); i++)
            QueuedWork(i)->Abandon();
        QueuedWork.Empty();
        bTimeToDie = true;
    }
    WorkAdded.notify_all();
    for (std::thread& thread : Threads)
        thread.join();
    Threads.clear();
    bTimeToDie = false;
}

// 82588768
void FQueuedThreadPoolThreads::AddQueuedWork(FQueuedWork* work)
{
    {
        const std::lock_guard<std::mutex> lock(Mutex);
        QueuedWork.AddItem(work);
    }
    WorkAdded.notify_one();
}

// 8243a718, with the pool's 82588830 that hands out the next work
void FQueuedThreadPoolThreads::Run()
{
#if defined(__vita__)
    port::SetThread("pool", port::WorkPriority);
#endif
    std::unique_lock<std::mutex> lock(Mutex);
    for (;;) {
        WorkAdded.wait(lock, [this] { return bTimeToDie || QueuedWork.Num(); });
        if (bTimeToDie)
            return;
        FQueuedWork* const work = QueuedWork(0);
        QueuedWork.Remove(0);
        lock.unlock();
        work->DoWork();
        work->Dispose();
        lock.lock();
    }
}
