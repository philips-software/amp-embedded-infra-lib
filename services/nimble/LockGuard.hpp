#ifndef SERVICES_LOCK_GUARD_HPP
#define SERVICES_LOCK_GUARD_HPP

// clang-format off
#include <FreeRTOS.h>
#include "semphr.h"
// clang-format on

namespace services
{
    class LockGuard
    {
    public:
        explicit LockGuard(SemaphoreHandle_t& semaphore)
            : semaphore{ semaphore }
        {
            xSemaphoreTake(semaphore, portMAX_DELAY);
        }

        LockGuard(const LockGuard&) = delete;
        LockGuard& operator=(const LockGuard&) = delete;
        LockGuard(LockGuard&&) = delete;
        LockGuard& operator=(LockGuard&&) = delete;

        ~LockGuard()
        {
            xSemaphoreGive(semaphore);
        }

    private:
        SemaphoreHandle_t& semaphore;
    };
}

#endif
