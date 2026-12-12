/**
 * @file `semaphore_unix.cpp`
 * @author Lucas Saragosa
 * @date 2022-10-17
 * @brief Semaphore implementation for UNIX (non Apple)
 */

#include "libsem/semaphore.hpp"

#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <semaphore.h>
#include <time.h>
#include <unistd.h>
#include <cstdio>
#include <errno.h>

static_assert(sizeof(sem_t*) <= sizeof(void*), "What??");

namespace libsem
{
    
    static void* _CreateSemaphore(void* pThis, uint32_t initialCount)
    {
        char Name[48];
        snprintf(Name, 32, "/libsem_%d_%p", getpid(), pThis);
        sem_t* pSemaphore = sem_open(Name, O_CREAT | O_EXCL, 0600, static_cast<int>(initialCount));
        if(pSemaphore != SEM_FAILED)
        {
            sem_unlink(Name);
        }
        return static_cast<void*>(pSemaphore);
    }
    
    static bool _WaitFor(void* pfHandle, uint32_t ms)
    {
        struct timespec ts;

        if (clock_gettime(CLOCK_REALTIME, &ts) == -1)
        {
            return -1;
        }

        ts.tv_sec  += (time_t)(ms / 1000);
        ts.tv_nsec += (long)((ms % 1000) * 1000000L);

        if (ts.tv_nsec >= 1'000'000'000)
        {
            ts.tv_sec  += 1;
            ts.tv_nsec -= 1'000'000'000L;
        }
        int ret;
        while ((ret = sem_timedwait(static_cast<sem_t*>(pfHandle), &ts)) == -1 && errno == EINTR)
        {
            continue;
        }
        return ret == 0;
    }
    
    // =============================== SEMAPHORE ===============================
    
    Semaphore::Semaphore(uint32_t initialCount)
    {

        _PlatformHandle = _CreateSemaphore(this, initialCount);
    }
    
    Semaphore::~Semaphore()
    {
        sem_close(static_cast<sem_t*>(_PlatformHandle));
        _PlatformHandle = 0;
    }
    
    void Semaphore::Wait()
    {
        sem_wait(static_cast<sem_t*>(_PlatformHandle));
    }
    
    bool Semaphore::WaitFor(uint32_t ms)
    {
        return _WaitFor(_PlatformHandle, ms);
    }
    
    bool Semaphore::Signal(uint32_t count)
    {
        if(count > LIBSEM_SIGNAL_SEMAPHORE_MAX)
        {
            return false;
        }
        for(uint32_t i = 0; i < count; i++)
        {
            sem_post(static_cast<sem_t*>(_PlatformHandle));
        }
        return true;
    }
    
    // ============================= LAZY SEMAPHORE =============================
    
    LazySemaphore::LazySemaphore() : _PlatformHandle(0), _LazyState(0)
    {
    }
    
    void LazySemaphore::Construct(uint32_t initialCount)
    {
        if(!_LazyState)
        {
            _LazyState = ~_LazyState;
            _PlatformHandle = _CreateSemaphore(this, initialCount);
        }
    }
    
    void LazySemaphore::Wait()
    {
        if(_LazyState)
        {
            sem_wait(static_cast<sem_t*>(_PlatformHandle));
        }
    }

    bool LazySemaphore::WaitFor(uint32_t timeoutMillis)
    {
        if(_LazyState)
        {
            return _WaitFor(_PlatformHandle, timeoutMillis);
        }
        else
        {
            return false;
        }
    }
    
    bool LazySemaphore::Signal(uint32_t count)
    {
        if(!_LazyState || count > LIBSEM_SIGNAL_SEMAPHORE_MAX)
        {
            return false;
        }
        for(uint32_t i = 0; i < count; i++)
        {
            sem_post(static_cast<sem_t*>(_PlatformHandle));
        }
        return true;
    }
    
    LazySemaphore::~LazySemaphore()
    {
        if(_LazyState)
        {
            sem_close(static_cast<sem_t*>(_PlatformHandle));
            _PlatformHandle = 0;
            _LazyState = 0;
        }
    }
    
}
