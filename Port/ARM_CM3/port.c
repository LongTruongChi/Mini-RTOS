
#include <stddef.h>
#include <stdint.h>
#include "tcb.h"
#include "scheduler.h"
#include "port.h"

#define SCB_ICSR  (*(volatile uint32_t *)0xE000ED04UL)
#define SCB_SHPR3 (*(volatile uint32_t *)0xE000ED20UL)

#define PENDSVSET_BIT (1UL << 28)

#define SYST_CSR (*(volatile uint32_t *)0xE000E010UL)
#define SYST_RVR (*(volatile uint32_t *)0xE000E014UL)
#define SYST_CVR (*(volatile uint32_t *)0xE000E018UL)

#define SYST_CSR_ENABLE    (1UL << 0)
#define SYST_CSR_TICKINT   (1UL << 1)
#define SYST_CSR_CLKSOURCE (1UL << 2)

#define SYSTEM_CLOCK_HZ 12000000UL

extern void port_start_first_task_asm(uint32_t *stack_ptr);

void port_request_context_switch(void)
{
    SCB_ICSR = PENDSVSET_BIT;
}

void port_start_first_task(void)
{
    TCB_t *task = scheduler_get_current_task();

    if (task == NULL || task->stack_ptr == NULL)
    {
        return;
    }

    port_start_first_task_asm(task->stack_ptr);
}

void port_systick_init(uint32_t tick_hz)
{
    uint32_t reload;

    if (tick_hz == 0U)
    {
        return;
    }

    reload = SYSTEM_CLOCK_HZ / tick_hz;

    if (reload == 0U || reload > 0x1000000UL)
    {
        return;
    }

    /* PendSV: lowest priority, SysTick: one level higher */
    SCB_SHPR3 = (SCB_SHPR3 & 0x0000FFFFUL) | (0xFFUL << 16) | (0xFEUL << 24);

    SYST_CSR = 0U;
    SYST_RVR = reload - 1U;
    SYST_CVR = 0U;

    SYST_CSR = SYST_CSR_CLKSOURCE | SYST_CSR_TICKINT | SYST_CSR_ENABLE;
}

void SysTick_Handler(void)
{
    scheduler_tick();

    if (scheduler_is_reschedule_required() != 0U)
    {
        port_request_context_switch();
    }
}
