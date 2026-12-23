#pragma once

#include "Common/Common.h"

#include <vector>
#include <mutex>
#include <condition_variable>

class TaskThread;
class ThreadTask;

class TaskThreadPool
{
public:

    TaskThreadPool();

    virtual ~TaskThreadPool();

    virtual bool Create(uint32 numThreads);

    virtual void Destroy();

    void WaitIdle();

    virtual void AddTask(ThreadTask* task);

    virtual bool RetractTask(ThreadTask* task);

    virtual ThreadTask* ReturnToPoolOrGetNextJob(TaskThread* thread);

    static TaskThreadPool* Allocate();

    int32 GetNumQueuedJobs() const
    {
        std::lock_guard<std::mutex> lock(m_SynchMutex);
        return static_cast<int32>(m_QueuedTask.size());
    }

    int32 GetNumThreads() const
    {
        std::lock_guard<std::mutex> lock(m_SynchMutex);
        return static_cast<int32>(m_AllThreads.size());
    }

protected:

    std::vector<ThreadTask*>        m_QueuedTask;
    std::vector<TaskThread*>        m_QueuedThreads;
    std::vector<TaskThread*>        m_AllThreads;

    mutable std::mutex              m_SynchMutex;
    std::condition_variable         m_Idle;
    bool                            m_TimeToDie = false;

};