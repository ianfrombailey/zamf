#include "PortSave.h"

#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <deque>
#include <mutex>
#include <pthread.h>
#ifdef __vita__
#include <psp2/kernel/threadmgr.h>
#endif

namespace {

struct Job {
    std::function<bool()> run;
    bool afterSuccess;
};

// each job holds a copy of the save, so the queue stays short
const size_t kMaxJobs = 4;
// BlFileMgr_CopyFile keeps 50 KB on the stack
const size_t kStackSize = 256 * 1024;

std::mutex s_mutex;
std::condition_variable s_changed;
std::deque<Job> s_jobs; // the first one is running
bool s_started;

void* L_Thread(void*)
{
#ifdef __vita__
    // below the game's priority, on the cores it does not use
    sceKernelChangeThreadPriority(sceKernelGetThreadId(), 0x10000100 + 20);
    sceKernelChangeThreadCpuAffinityMask(sceKernelGetThreadId(), SCE_KERNEL_CPU_MASK_USER_1 | SCE_KERNEL_CPU_MASK_USER_2);
#endif
    bool worked = true;
    unsigned logged = 0;
    std::unique_lock<std::mutex> lock(s_mutex);
    for (;;) {
        s_changed.wait(lock, [] { return !s_jobs.empty(); });
        Job& job = s_jobs.front(); // a deque's elements stay in place while others are added at its end
        if (worked || !job.afterSuccess) {
            lock.unlock();
            auto start = std::chrono::steady_clock::now();
            worked = job.run();
            long long ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();
            if (!worked)
                std::fprintf(stderr, "save: writing FAILED after %lld ms\n", ms);
            else if (logged++ < 20)
                std::fprintf(stderr, "save: written in %lld ms, off the game's thread\n", ms);
            lock.lock();
        }
        s_jobs.pop_front();
        s_changed.notify_all();
    }
    return nullptr;
}

}

void PortSave_Queue(std::function<bool()> job, bool afterSuccess)
{
    std::unique_lock<std::mutex> lock(s_mutex);
    if (!s_started) {
        pthread_attr_t attributes;
        pthread_attr_init(&attributes);
        pthread_attr_setstacksize(&attributes, kStackSize);
        pthread_attr_setdetachstate(&attributes, PTHREAD_CREATE_DETACHED);
        pthread_t thread;
        s_started = pthread_create(&thread, &attributes, L_Thread, nullptr) == 0;
        pthread_attr_destroy(&attributes);
    }
    if (!s_started) {
        std::fprintf(stderr, "save: no thread, written on the game's\n");
        job();
        return;
    }
    s_changed.wait(lock, [] { return s_jobs.size() < kMaxJobs; });
    s_jobs.push_back({std::move(job), afterSuccess});
    s_changed.notify_all();
}

void PortSave_Wait()
{
    std::unique_lock<std::mutex> lock(s_mutex);
    s_changed.wait(lock, [] { return s_jobs.empty(); });
}
