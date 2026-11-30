#include "bl_mutex.h"

#include "bl_debug.h"

#include <cstdlib>
#include <pthread.h>

// the original mallocs an unnamed posix semaphore (sem_init with 1). macOS has no unnamed semaphores, so the host
// builds the same binary semaphore from a pthread mutex and condition.
struct SBlSemaphore {
    pthread_mutex_t lock;
    pthread_cond_t changed;
    int value;
};

static int L_SemInit(SBlSemaphore* sem, int value)
{
    if (pthread_mutex_init(&sem->lock, nullptr) != 0)
        return -1;
    if (pthread_cond_init(&sem->changed, nullptr) != 0)
        return -1;
    sem->value = value;
    return 0;
}

// 0011fb14: null if the semaphore cannot be made (the block leaks, as in the original).
void* BlMutex_Create(const char* name)
{
    SBlSemaphore* sem = static_cast<SBlSemaphore*>(malloc(sizeof(SBlSemaphore)));
    if (L_SemInit(sem, 1) == -1) {
        BlDebug_PushError(kBlErrorBadOperation, __FILE__, __LINE__, false);
        sem = nullptr;
    }
    return sem;
}

// 0011fb64
void BlMutex_Destroy(void* mutex)
{
    SBlSemaphore* sem = static_cast<SBlSemaphore*>(mutex);
    pthread_cond_destroy(&sem->changed);
    pthread_mutex_destroy(&sem->lock);
    if (sem != nullptr)
        free(sem);
}

// 0011fb88: waits.
bool BlMutex_Lock(void* mutex)
{
    SBlSemaphore* sem = static_cast<SBlSemaphore*>(mutex);
    pthread_mutex_lock(&sem->lock);
    while (sem->value == 0)
        pthread_cond_wait(&sem->changed, &sem->lock);
    sem->value--;
    pthread_mutex_unlock(&sem->lock);
    return true;
}

// 0011fbb4
bool BlMutex_TryLock(void* mutex)
{
    SBlSemaphore* sem = static_cast<SBlSemaphore*>(mutex);
    pthread_mutex_lock(&sem->lock);
    bool taken = sem->value > 0;
    if (taken)
        sem->value--;
    pthread_mutex_unlock(&sem->lock);
    return taken;
}

// 0011fbe0
bool BlMutex_Unlock(void* mutex)
{
    SBlSemaphore* sem = static_cast<SBlSemaphore*>(mutex);
    pthread_mutex_lock(&sem->lock);
    sem->value++;
    pthread_cond_signal(&sem->changed);
    pthread_mutex_unlock(&sem->lock);
    return true;
}
