/**
 * @file `semaphore_apple.cpp`
 * @author Lucas Saragosa
 * @date 2022-10-17
 * @brief Semaphore implementation for apple devices
 */

#include "libsem/semaphore.hpp"

#include <dispatch/dispatch.h>

static_assert(sizeof(dispatch_semaphore_t) <= sizeof(void*), "Dispatch semaphore too large!");

namespace libsem
{
    
    // =============================== SEMAPHORE ===============================
    
    Semaphore::Semaphore(uint32_t initialCount)
    {
        _PlatformHandle = static_cast<void*>(dispatch_semaphore_create(static_cast<intptr_t>(initialCount)));
    }
    
    Semaphore::~Semaphore()
    {
        dispatch_release(static_cast<dispatch_semaphore_t>(_PlatformHandle));
        _PlatformHandle = 0;
    }
    
    void Semaphore::Wait()
    {
        dispatch_semaphore_wait(static_cast<dispatch_semaphore_t>(_PlatformHandle), DISPATCH_TIME_FOREVER);
    }
    
    bool Semaphore::WaitFor(uint32_t timeoutMillis)
    {
        const intptr_t millisNanos = static_cast<intptr_t>(timeoutMillis) * 1'000'000;
        return dispatch_semaphore_wait(static_cast<dispatch_semaphore_t>(_PlatformHandle), dispatch_time(DISPATCH_TIME_NOW, millisNanos)) != 0;
    }
    
    bool Semaphore::Signal(uint32_t count)
    {
        if(count > LIBSEM_SIGNAL_SEMAPHORE_MAX)
        {
            return false;
        }
        for(uint32_t i = 0; i < count; i++)
        {
            dispatch_semaphore_signal(static_cast<dispatch_semaphore_t>(_PlatformHandle));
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
            _PlatformHandle = static_cast<void*>(dispatch_semaphore_create(static_cast<intptr_t>(initialCount)));
        }
    }
    
    void LazySemaphore::Wait()
    {
        if(_LazyState)
        {
            dispatch_semaphore_wait(static_cast<dispatch_semaphore_t>(_PlatformHandle), DISPATCH_TIME_FOREVER);
        }
    }

    bool LazySemaphore::WaitFor(uint32_t timeoutMillis)
    {
        if(_LazyState)
        {
            const intptr_t millisNanos = static_cast<intptr_t>(timeoutMillis) * 1'000'000;
            return dispatch_semaphore_wait(static_cast<dispatch_semaphore_t>(_PlatformHandle), dispatch_time(DISPATCH_TIME_NOW, millisNanos)) != 0;
        }
        else
        {
            return false;
        }
    }
    
    bool LazySemaphore::Signal(uint32_t count)
    {
        if(!_LazyState || (count > LIBSEM_SIGNAL_SEMAPHORE_MAX))
        {
            return false;
        }
        for(uint32_t i = 0; i < count; i++)
        {
            dispatch_semaphore_signal(static_cast<dispatch_semaphore_t>(_PlatformHandle));
        }
        return true;
    }
    
    LazySemaphore::~LazySemaphore()
    {
        if(_LazyState)
        {
            dispatch_release(static_cast<dispatch_semaphore_t>(_PlatformHandle));
            _LazyState = 0;
            _PlatformHandle = 0;
        }
    }
    
}
