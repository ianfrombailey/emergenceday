#include "SubTasks.h"

void SubTask::execute()
{
    Function(Data);
    Owner->Release(this);
}

SubTasks::~SubTasks()
{
    for (SubTask* block : Blocks)
        delete[] block;
}

// the first task of the new block goes to the caller.
SubTask* SubTasks::Grow()
{
    SubTask* const block = new SubTask[BLOCK_SIZE];
    for (u32 i = 1; i < BLOCK_SIZE; ++i)
        Free.Push(&block[i]);
    const std::lock_guard<port::Lock> lock(Mutex);
    Blocks.push_back(block);
    return block;
}

void SubTasks::Run(s32 op, PxdTaskFunction function, void* data, void* user)
{
    SubTasks& tasks = *static_cast<SubTasks*>(user);
    if (op == PXD_TASK_RUN)
    {
        SubTask* task = static_cast<SubTask*>(tasks.Free.Pop());
        if (!task)
            task = tasks.Grow();
        task->Owner = &tasks;
        task->Function = function;
        task->Data = data;
        tasks.Scheduler->addTask(task);
    }
    else if (op == PXD_TASK_WAIT)
        tasks.Scheduler->waitTasksComplete();
}
