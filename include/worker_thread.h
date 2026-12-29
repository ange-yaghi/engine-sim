#ifndef ATG_ENGINE_SIM_WORKER_THREAD_H
#define ATG_ENGINE_SIM_WORKER_THREAD_H

#include <condition_variable>
#include <functional>
#include <mutex>
#include <thread>

// Runs one task at a time on a dedicated thread
class WorkerThread {
public:
    WorkerThread();
    ~WorkerThread();

    WorkerThread(const WorkerThread &) = delete;
    WorkerThread &operator=(const WorkerThread &) = delete;

    void start(std::function<void()> task);

    // Everything done by the task is visible to the caller on return
    void wait();

    // Asks the OS to treat the calling thread as latency-sensitive. On Apple
    // Silicon this keeps it on the performance cores.
    static void raiseCurrentThreadPriority();

private:
    void run();

    std::mutex m_lock;
    std::condition_variable m_cv;
    std::function<void()> m_task;
    bool m_busy;
    bool m_exit;

    std::thread m_thread;
};

#endif /* ATG_ENGINE_SIM_WORKER_THREAD_H */
