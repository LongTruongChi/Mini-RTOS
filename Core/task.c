#include <stdlib.h>
#include <stdint.h>
#include "tcb.h"
#include "ready_queue.h"
#include "port.h"

void task_delete(TCB_t *tcb)
{
    if (tcb != NULL)
    {
        free(tcb->stack_base);
        free(tcb);
    }
}

uint32_t task_init_stack(uint32_t stack_size, TCB_t *tcb)
{
    if((tcb == NULL)|| (stack_size ==0))
    {
        return 0;
    }

    tcb->stack_base = malloc(stack_size);
    if(tcb->stack_base == NULL)
    {
        return 0;
    }

    tcb->stack_ptr = tcb->stack_base;
    tcb->stack_size = stack_size;

    return 1;
}

/**
 * @brief Creates a new task control block (TCB) for a task in an operating system.
 *
 * @param task_func Pointer to the task function.
 * @param priority The priority of the task.
 * @param stack_size The size of the stack for the task.
 * @return A pointer to the newly created TCB.
 */

TCB_t *task_create(
    void (*task_func)(void),
    uint32_t priority,
    uint32_t stack_size)
{
    if(task_func == NULL || stack_size == 0 || priority >= MAX_PRIORITY)
    {
        return NULL;
    }
    
    //Allocate new TCB
    TCB_t *new_tcb = (TCB_t*)malloc(sizeof(TCB_t));
    if (new_tcb == NULL)
    {
        // Handle memory allocation failure
        return NULL;
    }

    if (task_init_stack(stack_size, new_tcb) == 0)
    {
        // Handle memory allocation failure
        free(new_tcb);
        return NULL;
    }

    ///Init
    new_tcb->task_func = task_func;
    new_tcb->priority = priority;

    /* Initialize Cortex-M3 initial stack frame */
    new_tcb->stack_ptr = port_task_stack_init(
        new_tcb->stack_base,
        new_tcb->stack_size,
        new_tcb->task_func);

    if(new_tcb->stack_ptr == NULL)
    {
        task_delete(new_tcb);
        return NULL;
    }

    new_tcb->time_slice = DEFAULT_TIME_SLICE;
    new_tcb->remaining_time_slice = DEFAULT_TIME_SLICE;

    new_tcb->state = TASK_READY;
    new_tcb->state_before_suspend = TASK_READY;

    new_tcb->wakeup_tick = 0U;
    new_tcb->is_delayed = 0U;
    new_tcb->delayed_before_suspend = 0U;
    
    new_tcb->task_id = 0U;

    new_tcb->next = NULL;
    new_tcb->delay_next = NULL;

    return new_tcb;
}