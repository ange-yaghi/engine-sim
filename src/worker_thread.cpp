#include "../include/worker_thread.h"

#include <utility>

#if defined(__APPLE__)
#include <pthread.h>
#endif

WorkerThread::WorkerThread() {
    m_busy = false;
    m_exit = false;
    m_thread = std::thread(&WorkerThread::run, this);
}

WorkerThread::~WorkerThread() {
    wait();

    {
        std::lock_guard<std::mutex> lock(m_lock);
        m_exit = true;
    }

    m_cv.notify_all();
    m_thread.join();
}

void WorkerThread::start(std::function<void()> task) {
    wait();

    {
        std::lock_guard<std::mutex> lock(m_lock);
        m_task = std::move(task);
        m_busy = true;
    }

    m_cv.notify_all();
}

void WorkerThread::wait() {
    std::unique_lock<std::mutex> lock(m_lock);
    m_cv.wait(lock, [this] { return !m_busy; });
}

void WorkerThread::raiseCurrentThreadPriority() {
#if defined(__APPLE__)
    pthread_set_qos_class_self_np(QOS_CLASS_USER_INTERACTIVE, 0);
#endif
}

void WorkerThread::run() {
    raiseCurrentThreadPriority();

    std::unique_lock<std::mutex> lock(m_lock);
    while (true) {
        m_cv.wait(lock, [this] { return m_busy || m_exit; });
        if (m_exit) return;

        lock.unlock();
        m_task();
        lock.lock();

        m_busy = false;
        m_cv.notify_all();
    }
}
