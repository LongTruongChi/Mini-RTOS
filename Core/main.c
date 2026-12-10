
#include <stdint.h>
#include "scheduler.h"
#include "tcb.h"
#include "port.h"
#include <stddef.h>

static volatile uint32_t task1_counter = 0U;
static volatile uint32_t task2_counter = 0U;

static void task1(void)
{
    while (1)
    {
        task1_counter++;
        task_delay(10U);
    }
}

static void task2(void)
{
    while (1)
    {
        task2_counter++;
        task_delay(20U);
    }
}

int main(void)
{
    TCB_t *task1_tcb;
    TCB_t *task2_tcb;

    task1_tcb = task_create(task1, 2U, 512U);
    task2_tcb = task_create(task2, 1U, 512U);

    if ((task1_tcb == NULL) || (task2_tcb == NULL))
    {
        while (1) { }
    }

    if (scheduler_add_task(task1_tcb) == 0U)
    {
        while (1) { }
    }

    if (scheduler_add_task(task2_tcb) == 0U)
    {
        while (1) { }
    }

    if (scheduler_start() == 0U)
    {
        while (1) { }
    }

    port_systick_init(1000U);

    port_start_first_task();

    while (1) { }
}
