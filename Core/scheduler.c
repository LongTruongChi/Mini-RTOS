#include <stdint.h>
#include <stddef.h>
#include "tcb.h"
#include "scheduler.h"
#include "ready_queue.h"
#include "delayed_queue.h"
#include "critical_section.h"
#ifndef SCHEDULER_TEST
#include "port.h"
#endif

static volatile uint8_t scheduler_fault = 0U;
static TCB_t *current_task = NULL;
static TCB_t *outgoing_task = NULL;
static TCB_t *idle_task_tcb = NULL;
static volatile uint32_t reschedule_required = 0U;
volatile uint32_t system_tick_count = 0U;


/* Private function prototypes */
static uint8_t scheduler_restore_running_task(TCB_t *task, uint8_t reset_time_slice);
static void scheduler_set_fault(void);
static void scheduler_schedule_internal(void);

#ifndef SCHEDULER_TEST
static uint8_t scheduler_create_idle_task(void);
static void idle_task(void);
#endif

static void scheduler_request_context_switch(void)
{
#ifndef SCHEDULER_TEST
    port_request_context_switch();
#endif
}

uint8_t scheduler_is_reschedule_required(void)
{
    return (uint8_t)reschedule_required;
}

uint8_t scheduler_is_idle_task(TCB_t *task)
{
    return (task != NULL && task == idle_task_tcb) ? 1U : 0U;
}

#ifndef SCHEDULER_TEST
static uint8_t scheduler_create_idle_task(void)
{
    if (idle_task_tcb != NULL)
    {
        return 1U;
    }

    idle_task_tcb = task_create(
        idle_task,
        IDLE_TASK_PRIORITY,
        IDLE_TASK_STACK_SIZE
    );

    if (idle_task_tcb == NULL)
    {
        return 0U;
    }

    if (scheduler_add_task(idle_task_tcb) == 0U)
    {
        task_delete(idle_task_tcb);
        idle_task_tcb = NULL;
        return 0U;
    }

    return 1U;
}

static void idle_task(void)
{
    while (1)
    {
        __asm volatile ("nop");
    }
}
#endif

static void scheduler_schedule_internal(void)
{
    int32_t highest_priority;
    TCB_t *next_task = NULL;
    TCB_t *running_task = NULL;

    if(scheduler_fault != 0U)
    {
        return;
    }

    if(reschedule_required == 0U)
    {
        return;
    }

    /* Recheck scheduler state */
    if(scheduler_fault != 0U || reschedule_required == 0U)
    {
        goto exit;
    }

    running_task = current_task;
    highest_priority = scheduler_get_highest_ready_priority();

    /* Case 1: No task is currently running */
    if(running_task == NULL)
    {
        next_task = scheduler_ready_dequeue(ready_queue);
        
        if(next_task == NULL && highest_priority >= 0)
        {
            scheduler_set_fault();
            goto exit;
        }

        if(next_task != NULL)
        {
            next_task->state = TASK_RUNNING;

            if(next_task->remaining_time_slice == 0U)
            {
                next_task->remaining_time_slice = next_task->time_slice;
            }

            current_task = next_task;
        }

        reschedule_required = 0U;
        goto exit;
    }

    /* Case 2: Higher-priority task is ready */
    if(highest_priority >= 0 && (uint32_t)(highest_priority) > running_task->priority)
    {
        running_task->state = TASK_READY;

        if(scheduler_ready_enqueue(running_task) != 1U)
        {
            if(scheduler_task_in_ready_queues(running_task) == 0U)
            {
                running_task->state = TASK_RUNNING;
            }
            else
            {
                current_task = NULL;
            }

            scheduler_set_fault();
            goto exit;
        }

        next_task = scheduler_ready_dequeue(ready_queue);

        if(next_task == NULL)
        {
            (void)scheduler_restore_running_task(running_task, 0U);
            scheduler_set_fault();
            goto exit;
        }

        next_task->state = TASK_RUNNING;

        if(next_task->remaining_time_slice == 0U)
        {
            next_task->remaining_time_slice = next_task->time_slice;
        }

        current_task = next_task;
    }

    /* Case 3: Round Robin */
    else if(highest_priority >= 0 && (uint32_t)(highest_priority) == running_task->priority && running_task->remaining_time_slice == 0U)
    {
        running_task->state = TASK_READY;

        if(scheduler_ready_enqueue(running_task) != 1U)
        {
            if(scheduler_task_in_ready_queues(running_task) == 0U)
            {
                running_task->state = TASK_RUNNING;
            }
            else
            {
                current_task = NULL;
            }

            scheduler_set_fault();
            goto exit;
        }

        next_task = scheduler_ready_dequeue(ready_queue);

        if(next_task == NULL)
        {
            (void)scheduler_restore_running_task(running_task, 1U);
            scheduler_set_fault();
            goto exit;
        }

        next_task->state = TASK_RUNNING;

        if(next_task->remaining_time_slice == 0U)
        {
            next_task->remaining_time_slice =
                next_task->time_slice;
        }

        current_task = next_task;
    }

    /* Case 4: No equal or higher-priority task */
    else if(running_task->remaining_time_slice == 0U)
    {
        running_task->remaining_time_slice = running_task->time_slice;
    }

    reschedule_required = 0U;

exit:
    return;
}

TCB_t *scheduler_get_current_task(void)
{
    return current_task;
}

void scheduler_tick(void)
{
    system_tick_count++;

    if(scheduler_fault != 0U)
    {
        return;
    }

    TCB_t *running_task = current_task;

    scheduler_wakeup_delayed_tasks();

    if(running_task != NULL && running_task->state == TASK_RUNNING)
    {
        if(running_task->remaining_time_slice > 0U)
        {
            running_task->remaining_time_slice--;
        }

        if(running_task->remaining_time_slice == 0U)
        {
            reschedule_required = 1U;
        }
    }
}

void scheduler_schedule(void)
{
#ifdef SCHEDULER_TEST

    taskENTER_CRITICAL();
    scheduler_schedule_internal();
    taskEXIT_CRITICAL();

#else

    if (current_task == NULL)
    {
        /* Initial scheduling before first task starts */
        taskENTER_CRITICAL();
        scheduler_schedule_internal();
        taskEXIT_CRITICAL();
    }
    else
    {
        taskENTER_CRITICAL();
        reschedule_required = 1U;
        taskEXIT_CRITICAL();

        scheduler_request_context_switch();
    }

#endif
}

void scheduler_block_current_task(void)
{
    taskENTER_CRITICAL();

    if(current_task == NULL || current_task == idle_task_tcb || current_task->state != TASK_RUNNING)
    {
        taskEXIT_CRITICAL();
        return;
    }

    scheduler_request_context_switch();

    current_task->state = TASK_BLOCKED;
    current_task->is_delayed = 0U;
    current_task->delayed_before_suspend = 0U;

    outgoing_task = current_task;
    current_task = NULL;

    reschedule_required = 1U;

    taskEXIT_CRITICAL();
}

uint8_t scheduler_unblock_task(TCB_t *task)
{
    uint8_t was_delayed;

    if(task == NULL)
    {
        return 0U;
    }

    taskENTER_CRITICAL();

    /* Task must be BLOCKED */
    if(task->state != TASK_BLOCKED)
    {
        goto error;
    }

    /* Validate delayed flag */
    if(task->is_delayed > 1U)
    {
        scheduler_set_fault();
        goto error;
    }

    was_delayed = task->is_delayed;

    /* Remove task from Delayed Queue if necessary */
    if(was_delayed == 1U)
    {
        if(delayed_queue_remove(&delayed_queue, task) != 1U)
        {
            scheduler_set_fault();
            goto error;
        }
    }

    /* BLOCKED -> READY */
    task->state = TASK_READY;
    task->is_delayed = 0U;

    /* Insert into Ready Queue */
    if(scheduler_ready_enqueue(task) != 1U)
    {
        /* Rollback state */
        task->state = TASK_BLOCKED;
        task->is_delayed = was_delayed;

        /* Restore Delayed Queue if necessary */
        if(was_delayed == 1U)
        {
            if(delayed_queue_enqueue(&delayed_queue, task) != 1U)
            {
                scheduler_set_fault();
            }
        }

        scheduler_set_fault();
        goto error;
    }

    /* Request rescheduling */
    reschedule_required = 1U;

    taskEXIT_CRITICAL();
    if (reschedule_required != 0U)
    {
        scheduler_request_context_switch();
    }
    return 1U;

error:
    taskEXIT_CRITICAL();
    return 0U;
}


void scheduler_change_priority(TCB_t *task, uint32_t new_priority)
{
    uint32_t old_priority;

    if(task == NULL || new_priority >= MAX_PRIORITY)
    {
        return;
    }

    taskENTER_CRITICAL();

    if(task->priority >= MAX_PRIORITY || task->priority == new_priority)
    {
        goto exit;
    }

    old_priority = task->priority;

    /* Case 1: Task is READY */
    if(task->state == TASK_READY)
    {
        /* Remove from old Ready Queue */
        if(ready_queue_remove(&ready_queue[old_priority], task) != 1U)
        {
            scheduler_set_fault();
            goto exit;
        }

        task->priority = new_priority;

        /* Insert into new Ready Queue */
        if(scheduler_ready_enqueue(task) != 1U)
        {
            /* Rollback priority */
            task->priority = old_priority;

            /* Restore old Ready Queue */
            if(scheduler_ready_enqueue(task) != 1U)
            {
                scheduler_set_fault();
            }

            goto exit;
        }

        reschedule_required = 1U;
    }

    /* Case 2: Task is RUNNING */
    else if(task->state == TASK_RUNNING)
    {
        if(task != current_task)
        {
            scheduler_set_fault();
            goto exit;
        }

        task->priority = new_priority;
        reschedule_required = 1U;
    }

    /* Case 3: Task is BLOCKED or SUSPENDED */
    else if(task->state == TASK_BLOCKED || task->state == TASK_SUSPENDED)
    {
        task->priority = new_priority;
    }

    if (reschedule_required != 0U)
    {
        scheduler_request_context_switch();
    }

exit:
    taskEXIT_CRITICAL();
}


void scheduler_suspend_task(TCB_t *task)
{

    if(task == NULL || task->priority >= MAX_PRIORITY)
    {
        return;
    }

    if(task_is_critical() != 0U)
    {
        return;
    }

    taskENTER_CRITICAL();

    /* Protect Idle Task */
    if(task == idle_task_tcb)
    {
        goto exit;
    }

    /* Recheck after entering critical section */
    if(task->state == TASK_SUSPENDED)
    {
        goto exit;
    }

    /* Case 1: Task is READY */
    if(task->state == TASK_READY)
    {
        if(ready_queue_remove(&ready_queue[task->priority], task) != 1U)
        {
            scheduler_set_fault();
            goto exit;
        }

        task->state_before_suspend = TASK_READY;
        task->delayed_before_suspend = 0U;
        task->state = TASK_SUSPENDED;

        reschedule_required = 1U;
    }

    /* Case 2: Task is RUNNING */
    else if(task->state == TASK_RUNNING)
    {
        if(current_task != task)
        {
            scheduler_set_fault();
            goto exit;
        }

        task->state_before_suspend = TASK_RUNNING;
        task->delayed_before_suspend = 0U;
        task->state = TASK_SUSPENDED;

        outgoing_task = current_task;
        current_task = NULL;
        reschedule_required = 1U;
    }

    /* Case 3: Task is BLOCKED */
    else if(task->state == TASK_BLOCKED)
    {
        if(task->is_delayed > 1U)
        {
            scheduler_set_fault();
            goto exit;
        }

        /* Save delayed information before suspension */
        task->delayed_before_suspend = task->is_delayed;

        /* Remove only if task belongs to Delayed Queue */
        if(task->is_delayed == 1U)
        {
            if(delayed_queue_remove(&delayed_queue, task) != 1U)
            {
                scheduler_set_fault();
                goto exit;
            }

            task->is_delayed = 0U;
        }

        task->state_before_suspend = TASK_BLOCKED;
        task->state = TASK_SUSPENDED;
    }

    else
    {
        scheduler_set_fault();
    }

    if (reschedule_required != 0U)
    {
        scheduler_request_context_switch();
    }

exit:
    taskEXIT_CRITICAL();
}

void scheduler_resume_task(TCB_t *task)
{
    uint8_t should_switch = 0U;

    if(task == NULL ||
       task_is_critical() != 0U ||
       task == idle_task_tcb ||
       task->priority >= MAX_PRIORITY)
    {
        return;
    }

    taskENTER_CRITICAL();

    /* Recheck after entering critical section */
    if(task->state != TASK_SUSPENDED)
    {
        goto exit;
    }

    /* Case 1: Previously READY or RUNNING */
    if(task->state_before_suspend == TASK_READY ||
       task->state_before_suspend == TASK_RUNNING)
    {
        task->state = TASK_READY;
        task->is_delayed = 0U;

        if(scheduler_ready_enqueue(task) != 1U)
        {
            task->state = TASK_SUSPENDED;
            scheduler_set_fault();
            goto exit;
        }

        task->delayed_before_suspend = 0U;
        reschedule_required = 1U;
        should_switch = 1U;
    }

    /* Case 2: Previously BLOCKED */
    else if(task->state_before_suspend == TASK_BLOCKED)
    {
        if(task->delayed_before_suspend > 1U)
        {
            scheduler_set_fault();
            goto exit;
        }

        /* Case 2.1: Previously blocked by Task Delay */
        if(task->delayed_before_suspend == 1U)
        {
            if(scheduler_is_timeout(system_tick_count,
                                    task->wakeup_tick) != 0U)
            {
                /* Delay has expired */
                task->state = TASK_READY;
                task->is_delayed = 0U;

                if(scheduler_ready_enqueue(task) != 1U)
                {
                    task->state = TASK_SUSPENDED;
                    scheduler_set_fault();
                    goto exit;
                }

                reschedule_required = 1U;
                should_switch = 1U;
            }
            else
            {
                /* Delay has not expired */
                task->state = TASK_BLOCKED;
                task->is_delayed = 1U;

                if(delayed_queue_enqueue(&delayed_queue, task) != 1U)
                {
                    task->state = TASK_SUSPENDED;
                    task->is_delayed = 0U;
                    scheduler_set_fault();
                    goto exit;
                }
            }
        }

        /* Case 2.2: Previously blocked normally */
        else
        {
            task->state = TASK_BLOCKED;
            task->is_delayed = 0U;
        }

        task->delayed_before_suspend = 0U;
    }

    else
    {
        scheduler_set_fault();
        goto exit;
    }

exit:
    taskEXIT_CRITICAL();

    if(should_switch != 0U)
    {
        scheduler_request_context_switch();
    }
}

void task_delay(uint32_t ticks)
{
    TCB_t *task = NULL;
    uint8_t should_switch = 0U;

    if(ticks == 0U || ticks >= 0x80000000U || task_is_critical() != 0U)
    {
        return;
    }

    taskENTER_CRITICAL();

    /* Recheck after entering critical section */
    task = current_task;

    if(task == NULL || task->state != TASK_RUNNING || task == idle_task_tcb)
    {
        goto exit;
    }

    /* Calculate wakeup time */
    task->wakeup_tick = system_tick_count + ticks;

    /* RUNNING -> BLOCKED */
    task->state = TASK_BLOCKED;

    task->is_delayed = 1U;
    
    /* Insert into Delayed Queue */
    if(delayed_queue_enqueue(&delayed_queue, task) != 1U)
    {
        task->state = TASK_RUNNING;
        task->is_delayed = 0U;

        scheduler_set_fault();
        goto exit;
    }

    /* Release current task */
    outgoing_task = current_task;
    current_task = NULL;
    reschedule_required = 1U;
    should_switch = 1U;

exit:
    taskEXIT_CRITICAL();

    if (should_switch != 0U)
    {
        scheduler_request_context_switch();
    }
}

void scheduler_wakeup_delayed_tasks(void)
{
    TCB_t *task = NULL;

    if(scheduler_fault != 0U)
    {
        return;
    }

    while(delayed_queue.head != NULL)
    {
        /* Get the first delayed task */
        task = delayed_queue.head;

        /* Check task invariant */
        if(task->state != TASK_BLOCKED || task->is_delayed != 1U)
        {
            scheduler_set_fault();
            break;
        }

        /* Check timeout */
        if(scheduler_is_timeout(system_tick_count,
                                task->wakeup_tick) == 0U)
        {
            break;
        }

        /* Remove expired task from Delayed Queue */
        task = delayed_queue_dequeue(&delayed_queue);

        if(task == NULL)
        {
            scheduler_set_fault();
            break;
        }

        /* BLOCKED -> READY */
        task->state = TASK_READY;
        task->is_delayed = 0U;

        /* Insert into Ready Queue */
        if(scheduler_ready_enqueue(task) != 1U)
        {
            /* Rollback state */
            task->state = TASK_BLOCKED;
            task->is_delayed = 1U;

            /* Restore Delayed Queue */
            if(delayed_queue_enqueue(&delayed_queue, task) != 1U)
            {
                scheduler_set_fault();
                break;
            }

            scheduler_set_fault();
            break;
        }

        /* Request rescheduling */
        reschedule_required = 1U;
    }
}

uint8_t scheduler_is_timeout(uint32_t current_tick, uint32_t wakeup_tick)
{
    uint32_t diff = current_tick - wakeup_tick;

    return (diff < 0x80000000U) ? 1U : 0U;
}

static uint8_t scheduler_restore_running_task(TCB_t *task, uint8_t reset_time_slice)
{
    if(task == NULL || task->priority >= MAX_PRIORITY)
    {
        return 0U;
    }

    if(ready_queue_remove(&ready_queue[task->priority], task) != 1U)
    {
        return 0U;
    }

    task->state = TASK_RUNNING;

    if(reset_time_slice != 0U)
    {
        task->remaining_time_slice = task->time_slice;
    }

    current_task = task;

    return 1U;
}

static void scheduler_set_fault(void)
{
    scheduler_fault = 1U;
    reschedule_required = 0U;
}

uint8_t scheduler_add_task(TCB_t *task)
{
    if(task == NULL)
    {
        return 0U;
    }

    taskENTER_CRITICAL();

    if(task->state != TASK_READY ||
       task->priority >= MAX_PRIORITY ||
       task->is_delayed != 0U ||
       task->delayed_before_suspend != 0U)
    {
        taskEXIT_CRITICAL();
        return 0U;
    }

    if(scheduler_ready_enqueue(task) != 1U)
    {
        taskEXIT_CRITICAL();
        return 0U;
    }

    reschedule_required = 1U;

    taskEXIT_CRITICAL();

    return 1U;
}

uint8_t scheduler_start(void)
{
    uint8_t result = 0U;

    taskENTER_CRITICAL();

    if (scheduler_fault != 0U || current_task != NULL)
    {
        taskEXIT_CRITICAL();
        return 0U;
    }

#ifndef SCHEDULER_TEST
    taskEXIT_CRITICAL();

    if (scheduler_create_idle_task() == 0U)
    {
        return 0U;
    }

    taskENTER_CRITICAL();

    if (scheduler_fault != 0U || current_task != NULL)
    {
        taskEXIT_CRITICAL();
        return 0U;
    }
#endif

    if (scheduler_get_highest_ready_priority() < 0)
    {
        taskEXIT_CRITICAL();
        return 0U;
    }

    reschedule_required = 1U;

    taskEXIT_CRITICAL();

    scheduler_schedule();

    taskENTER_CRITICAL();

    if (scheduler_fault == 0U &&
        current_task != NULL &&
        current_task->state == TASK_RUNNING)
    {
        result = 1U;
    }

    taskEXIT_CRITICAL();

    return result;
}

uint32_t *scheduler_context_switch(uint32_t *saved_sp)
{
    TCB_t *task;

    if (saved_sp == NULL)
    {
        scheduler_set_fault();
        return NULL;
    }

    if (outgoing_task != NULL)
    {
        task = outgoing_task;
    }
    else
    {
        task = current_task;
    }

    if (task == NULL)
    {
        scheduler_set_fault();
        return NULL;
    }

    task->stack_ptr = saved_sp;

    outgoing_task = NULL;

    scheduler_schedule_internal();

    if (current_task == NULL)
    {
        return NULL;
    }

    return current_task->stack_ptr;
}

#ifdef SCHEDULER_TEST
void scheduler_test_reset(void)
{
    taskENTER_CRITICAL();
    outgoing_task = NULL;
    ready_queue_init(ready_queue);
    delayed_queue_init(&delayed_queue);

    current_task = NULL;
    scheduler_fault = 0U;
    reschedule_required = 0U;
    system_tick_count = 0U;

    taskEXIT_CRITICAL();
}

static uint8_t scheduler_test_task_known(TCB_t *target,
                                        TCB_t **tasks,
                                        uint32_t count)
{
    uint32_t i;

    for(i = 0U; i < count; i++)
    {
        if(tasks[i] == target)
        {
            return 1U;
        }
    }

    return 0U;
}

uint8_t scheduler_validate_invariants(TCB_t **tasks,
                                      uint32_t count)
{
    uint32_t i;
    uint32_t j;
    uint32_t steps;
    uint32_t ready_count;
    uint32_t delayed_count;
    uint32_t running_count = 0U;
    TCB_t *node;
    TCB_t *last;

    if(count > 0U && tasks == NULL)
    {
        return 0U;
    }

    /* Check task registry */
    for(i = 0U; i < count; i++)
    {
        if(tasks[i] == NULL)
        {
            return 0U;
        }

        for(j = i + 1U; j < count; j++)
        {
            if(tasks[i] == tasks[j])
            {
                return 0U;
            }
        }
    }

    /* Check Ready Queues */
    for(i = 0U; i < MAX_PRIORITY; i++)
    {
        if((ready_queue[i].head == NULL) !=
           (ready_queue[i].tail == NULL))
        {
            return 0U;
        }

        node = ready_queue[i].head;
        last = NULL;
        steps = 0U;

        while(node != NULL)
        {
            if(steps >= count)
            {
                return 0U;
            }

            if(scheduler_test_task_known(node, tasks, count) == 0U)
            {
                return 0U;
            }

            if(node->state != TASK_READY ||
               node->priority != i)
            {
                return 0U;
            }

            last = node;
            node = node->next;
            steps++;
        }

        if(last != ready_queue[i].tail)
        {
            return 0U;
        }
    }

    /* Check Delayed Queue */
    if((delayed_queue.head == NULL) !=
       (delayed_queue.tail == NULL))
    {
        return 0U;
    }

    node = delayed_queue.head;
    last = NULL;
    steps = 0U;

    while(node != NULL)
    {
        if(steps >= count)
        {
            return 0U;
        }

        if(scheduler_test_task_known(node, tasks, count) == 0U)
        {
            return 0U;
        }

        if(node->state != TASK_BLOCKED ||
           node->is_delayed != 1U)
        {
            return 0U;
        }

        last = node;
        node = node->delay_next;
        steps++;
    }

    if(last != delayed_queue.tail)
    {
        return 0U;
    }

    /* Check each task's state and queue membership */
    for(i = 0U; i < count; i++)
    {
        ready_count = 0U;
        delayed_count = 0U;

        for(j = 0U; j < MAX_PRIORITY; j++)
        {
            node = ready_queue[j].head;
            steps = 0U;

            while(node != NULL)
            {
                if(node == tasks[i])
                {
                    ready_count++;
                }

                node = node->next;
                steps++;
            }
        }

        node = delayed_queue.head;
        steps = 0U;

        while(node != NULL)
        {
            if(node == tasks[i])
            {
                delayed_count++;
            }

            node = node->delay_next;
            steps++;
        }

        switch(tasks[i]->state)
        {
            case TASK_READY:
                if(ready_count != 1U ||
                   delayed_count != 0U ||
                   tasks[i]->is_delayed != 0U)
                {
                    return 0U;
                }
                break;

            case TASK_RUNNING:
                if(ready_count != 0U ||
                   delayed_count != 0U ||
                   tasks[i]->is_delayed != 0U ||
                   current_task != tasks[i])
                {
                    return 0U;
                }

                running_count++;
                break;

            case TASK_BLOCKED:
                if(ready_count != 0U)
                {
                    return 0U;
                }

                if(tasks[i]->is_delayed == 1U)
                {
                    if(delayed_count != 1U)
                    {
                        return 0U;
                    }
                }
                else if(tasks[i]->is_delayed == 0U)
                {
                    if(delayed_count != 0U)
                    {
                        return 0U;
                    }
                }
                else
                {
                    return 0U;
                }
                break;

            case TASK_SUSPENDED:
                if(ready_count != 0U ||
                   delayed_count != 0U ||
                   tasks[i]->is_delayed != 0U)
                {
                    return 0U;
                }
                break;

            default:
                return 0U;
        }
    }

    /* At most one RUNNING task */
    if(running_count > 1U)
    {
        return 0U;
    }

    /* current_task must agree with RUNNING task count */
    if((current_task == NULL && running_count != 0U) ||
       (current_task != NULL && running_count != 1U))
    {
        return 0U;
    }

    return 1U;
}




#endif