/**
 * @file `semaphore_win32.cpp`
 * @author Lucas Saragosa
 * @date 2022-10-17
 * @brief Semaphore implementation for Windows
 */

#include "libsem/semaphore.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <cstdint>
#include <Windows.h>

static_assert(sizeof(HANDLE) <= sizeof(void*), "Windows handle is too large!");

namespace libsem
{
    
    static void* _CreateSemaphore(uint32_t initialCount)
    {
        constexpr LONG maxCount = 0x7FFFFFFF;
        LONG init;
        
        if(initialCount > static_cast<uint32_t>(maxCount))
        {
            init = maxCount;
        }
        else
        {
            init = static_cast<LONG>(initialCount);
        }
        
        return CreateSemaphoreW(nullptr, init, maxCount, nullptr);
    }
    
    static bool _WaitSemaphore(void* pSemaphore, uint32_t timeoutMillis)
    {
        HANDLE hSem = static_cast<HANDLE>(pSemaphore);
        DWORD tmOut = static_cast<DWORD>(timeoutMillis);
        if (pSemaphore == nullptr)
        {
            return false;
        }
        DWORD result = WaitForSingleObject(hSem, tmOut);
        return (result == WAIT_OBJECT_0);
    }
    
    static bool _SignalSemaphore(void* pSemaphore, uint32_t count)
    {
        HANDLE hSem = static_cast<HANDLE>(pSemaphore);
        LONG lCount = static_cast<LONG>(count);
        constexpr LONG maxCount = 0x7FFFFFFF;
        if (pSemaphore == nullptr || count == 0)
        {
            return false;
        }
        if (count > static_cast<uint32_t>(maxCount))
        {
            return false;
        }
        
        return ReleaseSemaphore(hSem, lCount, nullptr) != 0;
    }
    
    // =============================== SEMAPHORE ===============================
    
    Semaphore::Semaphore(uint32_t initialCount)
    {
        _PlatformHandle = _CreateSemaphore(initialCount);
    }
    
    Semaphore::~Semaphore()
    {
        if (_PlatformHandle != nullptr)
        {
            CloseHandle(static_cast<HANDLE>(_PlatformHandle));
            _PlatformHandle = nullptr;
        }
    }
    
    void Semaphore::Wait()
    {
        if (_PlatformHandle != nullptr)
        {
            WaitForSingleObject(static_cast<HANDLE>(_PlatformHandle), INFINITE);
        }
    }
    
    bool Semaphore::WaitFor(uint32_t timeoutMillis)
    {
        return _WaitSemaphore(_PlatformHandle, timeoutMillis);
    }
    
    bool Semaphore::Signal(uint32_t count)
    {
        if(count > LIBSEM_SIGNAL_SEMAPHORE_MAX)
        {
            return false;
        }
        return _SignalSemaphore(_PlatformHandle, count);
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
            _PlatformHandle = _CreateSemaphore(initialCount);
        }
    }
    
    void LazySemaphore::Wait()
    {
        if(_LazyState && _PlatformHandle)
        {
            WaitForSingleObject(static_cast<HANDLE>(_PlatformHandle), INFINITE);
        }
    }

    bool LazySemaphore::WaitFor(uint32_t timeoutMillis)
    {
        if(_LazyState)
        {
            return _WaitSemaphore(_PlatformHandle, timeoutMillis);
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
        return _SignalSemaphore(_PlatformHandle, count);
    }
    
    LazySemaphore::~LazySemaphore()
    {
        if (_LazyState && _PlatformHandle != nullptr)
        {
            CloseHandle(static_cast<HANDLE>(_PlatformHandle));
            _PlatformHandle = nullptr;
            _LazyState = 0;
        }
    }
    
}
