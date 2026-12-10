#include "critical_section.h"
#include <stdint.h>

static uint32_t critical_nesting = 0U;
static uint32_t critical_saved_primask = 0U;

static inline uint32_t port_get_primask(void)
{
    uint32_t primask;

    __asm volatile (
        "MRS %0, PRIMASK"
        : "=r" (primask)
        :
        : "memory"
    );

    return primask;
}

static inline void port_disable_irq(void)
{
    __asm volatile (
        "CPSID i"
        :
        :
        : "memory"
    );
}

static inline void port_set_primask(uint32_t primask)
{
    __asm volatile (
        "MSR PRIMASK, %0"
        :
        : "r" (primask)
        : "memory"
    );
}

void taskENTER_CRITICAL(void)
{
    uint32_t primask = port_get_primask();

    port_disable_irq();

    if (critical_nesting == 0U)
    {
        critical_saved_primask = primask;
    }

    critical_nesting++;
}

void taskEXIT_CRITICAL(void)
{
    if (critical_nesting > 0U)
    {
        critical_nesting--;

        if (critical_nesting == 0U)
        {
            port_set_primask(critical_saved_primask);
        }
    }
}

uint8_t task_is_critical(void)
{
    return (critical_nesting > 0U) ? 1U : 0U;
}