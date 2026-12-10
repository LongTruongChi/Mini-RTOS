
#include <stddef.h>
#include <stdint.h>
#include "tcb.h"

static void task_exit_error(void)
{
    while (1)
    {
        /* Trap if task returns */
    }
}

uint32_t *port_task_stack_init(
    uint32_t *stack_base,
    uint32_t stack_size,
    void (*task_func)(void))
{
    if (stack_base == NULL || stack_size < 64U || task_func == NULL)
    {
        return NULL;
    }

    uint32_t i;
    uintptr_t stack_base_addr = (uintptr_t)stack_base;

    if (stack_size > UINTPTR_MAX - stack_base_addr)
    {
        return NULL;
    }

    uintptr_t stack_top = stack_base_addr + stack_size;

    /* Align stack top to 8 bytes */
    stack_top &= ~((uintptr_t)0x7U);

    if ((stack_top < stack_base_addr) ||
        ((stack_top - stack_base_addr) < 64U))
    {
        return NULL;
    }

    uint32_t *sp = (uint32_t *)stack_top;
    sp -= 16U;

    /* Software-saved registers: R4-R11 */
    for (i = 0U; i < 8U; i++)
    {
        sp[i] = 0U;
    }

    /* Hardware-saved registers: R0-R3, R12 */
    for (i = 8U; i < 13U; i++)
    {
        sp[i] = 0U;
    }

    /* LR */
    sp[13] = (uint32_t)(uintptr_t)task_exit_error;

    /* PC */
    sp[14] = (uint32_t)(uintptr_t)task_func;

    /* xPSR: Thumb state */
    sp[15] = 0x01000000U;

    return sp;
}
