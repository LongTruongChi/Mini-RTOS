#include "tcb.h"
#include "delayed_queue.h"
#include <stddef.h>
#include <stdint.h>

Delayed_Queue_t delayed_queue;

static uint8_t delayed_tick_before(uint32_t tick_a, uint32_t tick_b)
{
    return ((int32_t)(tick_a - tick_b) < 0) ? 1U : 0U;
}

uint8_t delayed_queue_enqueue(Delayed_Queue_t *queue, TCB_t *task)
{
    TCB_t *previous = NULL;
    TCB_t *current = NULL;

    if(queue == NULL || task == NULL || task->state != TASK_BLOCKED || task->is_delayed != 1U)
    {
        return 0U;
    }

    /* Check queue invariant */
    if((queue->head == NULL && queue->tail != NULL) || (queue->head != NULL && queue->tail == NULL))
    {
        return 0U;
    }

    /* Check duplicate task */
    current = queue->head;

    while(current != NULL)
    {
        if(current == task)
        {
            return 0U;
        }

        current = current->delay_next;
    }

    /* Find insertion position */
    previous = NULL;
    current = queue->head;

    while(current != NULL && delayed_tick_before(current->wakeup_tick, task->wakeup_tick) != 0U)
    {
        previous = current;
        current = current->delay_next;
    }

    /* Insert at head */
    if(previous == NULL)
    {
        task->delay_next = queue->head;
        queue->head = task;

        if(queue->tail == NULL)
        {
            queue->tail = task;
        }
    }
    /* Insert at tail */
    else if(current == NULL)
    {
        previous->delay_next = task;
        task->delay_next = NULL;
        queue->tail = task;
    }
    /* Insert at middle */
    else
    {
        previous->delay_next = task;
        task->delay_next = current;
    }

    return 1U;
}

TCB_t *delayed_queue_dequeue(Delayed_Queue_t *queue)
{
    if(queue == NULL || queue->head == NULL)
    {
        return NULL;
    }
    TCB_t *storage_task = NULL;
    storage_task = queue->head;
    queue->head = queue->head->delay_next;

    if(queue->head == NULL)
    {
        queue->tail = NULL;
    }

    storage_task->delay_next = NULL;

    return storage_task;
}


uint8_t delayed_queue_remove(Delayed_Queue_t *queue, TCB_t *task)
{
    if(queue == NULL || task == NULL || queue->head == NULL)
    {
        return 0U;
    }

    TCB_t *previous = NULL;
    TCB_t *current = queue->head;

    /* Find task */
    while(current != NULL && current != task)
    {
        previous = current;
        current = current->delay_next;
    }

    if(current == NULL)
    {
        return 0U;
    }

    /* Remove head */
    if(previous == NULL)
    {
        queue->head = current->delay_next;
    }
    else
    {
        previous->delay_next = current->delay_next;
    }

    /* Update tail */
    if(current == queue->tail)
    {
        queue->tail = previous;
    }

    /* Detach task */
    current->delay_next = NULL;

    return 1U;
}

void delayed_queue_init(Delayed_Queue_t *queue)
{
    if(queue == NULL)
    {
        return;
    }

    queue->head = NULL;
    queue->tail = NULL;
}