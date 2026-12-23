#include "TaskThreadPool.h"
#include "TaskThread.h"
#include "ThreadTask.h"

TaskThreadPool::TaskThreadPool()
{

}

TaskThreadPool::~TaskThreadPool()
{
    Destroy();
}

bool TaskThreadPool::Create(uint32 numThreads)
{
    if (numThreads == 0) {
        return false;
    }
    m_TimeToDie = false;
    for (uint32 i = 0; i < numThreads; ++i)
    {
        TaskThread* thread = new TaskThread();
        if (!thread->Create(this)) {
            delete thread;
            Destroy();
            return false;
        }
        m_AllThreads.push_back(thread);
        m_QueuedThreads.push_back(thread);
    }
    return true;
}

void TaskThreadPool::WaitIdle()
{
    std::unique_lock<std::mutex> lock(m_SynchMutex);
    m_Idle.wait(lock, [this] {
        return m_QueuedTask.empty() && m_QueuedThreads.size() == m_AllThreads.size();
    });
}

void TaskThreadPool::Destroy()
{
    std::vector<ThreadTask*> pending;
    {
        std::lock_guard<std::mutex> lock(m_SynchMutex);
        m_TimeToDie = true;
        pending.swap(m_QueuedTask);
    }
    for (auto* task : pending) {
        task->Abandon();
    }
    WaitIdle();
    std::vector<TaskThread*> threads;
    {
        std::lock_guard<std::mutex> lock(m_SynchMutex);
        threads.swap(m_AllThreads);
        m_QueuedThreads.clear();
    }
    for (auto* thread : threads) {
        thread->KillThread();
        delete thread;
    }
}

void TaskThreadPool::AddTask(ThreadTask* task)
{
    std::unique_lock<std::mutex> lock(m_SynchMutex);
    if (m_TimeToDie || m_AllThreads.empty()) {
        lock.unlock();
        task->Abandon();
    } else if (m_QueuedThreads.empty()) {
        m_QueuedTask.push_back(task);
    } else {
        TaskThread* thread = m_QueuedThreads.back();
        m_QueuedThreads.pop_back();
        thread->DoWork(task);
    }
}

bool TaskThreadPool::RetractTask(ThreadTask* task)
{
    std::lock_guard<std::mutex> lock(m_SynchMutex);

    bool retracted = false;

    for (int32 i = 0; i < m_QueuedTask.size(); ++i)
    {
        if (m_QueuedTask[i] == task)
        {
            retracted = true;
            m_QueuedTask.erase(m_QueuedTask.begin() + i);
            break;
        }
    }

    return retracted;
}

ThreadTask* TaskThreadPool::ReturnToPoolOrGetNextJob(TaskThread* thread)
{
    ThreadTask* task = nullptr;

    std::lock_guard<std::mutex> lock(m_SynchMutex);

    if (m_QueuedTask.size() > 0)
    {
        task = m_QueuedTask.back();
        m_QueuedTask.pop_back();
    }

    if (task == nullptr)
    {
        m_QueuedThreads.push_back(thread);
        if (m_QueuedThreads.size() == m_AllThreads.size()) {
            m_Idle.notify_all();
        }
    }

    return task;
}

TaskThreadPool* TaskThreadPool::Allocate()
{
    return new TaskThreadPool();
}