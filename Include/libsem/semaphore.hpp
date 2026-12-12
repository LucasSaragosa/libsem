/**
 * @file `semaphore.hpp`
 * @author Lucas Saragosa
 * @date 2022-10-17
 * @brief Semaphore shared header
 */

#ifndef _LIBSEM_SEMAPHORE_H
#define _LIBSEM_SEMAPHORE_H

#include <cstdint>

// Max value for count in semaphore post. Predefine if needed.
// This cannot be too high, as some platforms loop this many times.
#ifndef LIBSEM_SIGNAL_SEMAPHORE_MAX
#define LIBSEM_SIGNAL_SEMAPHORE_MAX 0x100
#endif

namespace libsem
{
    
    // Standard semaphore
    class Semaphore
    {
    public:
        
        explicit Semaphore(uint32_t initialCount);
        
        Semaphore  (const Semaphore&) = delete;
        Semaphore& operator=(const Semaphore&) = delete;
        
        void Wait();
        
        bool WaitFor(uint32_t timeoutMillis);
        
        bool Signal(uint32_t count);
        
        inline bool TryWait();
        
        // Release platform handles
        ~Semaphore();
        
    private:
        
        void* _PlatformHandle;
        
    };
    
    // Semaphore w/o RAII except on destruct
    class LazySemaphore
    {
    public:
        
        LazySemaphore();
        
        LazySemaphore  (const LazySemaphore&) = delete;
        LazySemaphore& operator=(const LazySemaphore&) = delete;
        
        void Construct(uint32_t initialCount);
        
        inline bool Constructed();
        
        void Wait();
        
        bool WaitFor(uint32_t timeoutMillis);
        
        bool Signal(uint32_t count);
        
        inline bool TryWait();
        
        // Release platform handles
        ~LazySemaphore();
        
    private:
        
        void* _PlatformHandle;
        uint32_t _LazyState;
        
    };
    
    inline bool Semaphore::TryWait()
    {
        return WaitFor(0);
    }
    
    inline bool LazySemaphore::TryWait()
    {
        return WaitFor(0);
    }
    
    inline bool LazySemaphore::Constructed()
    {
        return _LazyState != 0;
    }
    
}

#endif //
