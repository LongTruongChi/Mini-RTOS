#include <stdint.h>
#include <stddef.h>
#include "tcb.h"
#include "ready_queue.h"

/* Private function prototypes */
static uint8_t ready_queue_contains(Ready_Queue_t *queue, TCB_t *task);
uint8_t scheduler_task_in_ready_queues(TCB_t *task);

Ready_Queue_t ready_queue[MAX_PRIORITY];

uint8_t ready_queue_enqueue(Ready_Queue_t *queue, TCB_t *task)
{
    if(queue == NULL || task == NULL || task->state != TASK_READY || ready_queue_contains(queue, task) == 1U)
    {
        return 0U;
    }

    // Case 1: Empty queue
    if(queue->head == NULL)
    {
        if(queue->tail != NULL)
        {
            return 0U;
        }

        task->next = NULL;
        queue->head = task;
        queue->tail = task;
    }
    // Case 2: Non-empty queue
    else
    {
        if(queue->tail == NULL)
        {
            return 0U;
        }

        task->next = NULL;
        queue->tail->next = task;
        queue->tail = task;
    }

    return 1U;
}

TCB_t *ready_queue_dequeue(Ready_Queue_t *queue)
{
    TCB_t *storage_first_task = NULL;

    if (queue ==NULL || queue->head == NULL)
    {
        return NULL;
    }

    storage_first_task = queue->head;
    queue->head = queue->head->next;

    if(queue->head == NULL)
    {
        queue->tail = NULL;
    }

    storage_first_task->next = NULL;

    return storage_first_task;

}

void ready_queue_init(Ready_Queue_t *queue_array)
{
    uint32_t i;

    if (queue_array == NULL)
        return;

    for (i = 0; i < MAX_PRIORITY; i++)
    {
        queue_array[i].head = NULL;
        queue_array[i].tail = NULL;
    }
}

uint8_t scheduler_ready_enqueue(TCB_t *task)
{
    if(task == NULL || task->state != TASK_READY)
    {
        return 0U;
    }

    if(task->priority >= MAX_PRIORITY)
    {
        return 0U;
    }

    if(scheduler_task_in_ready_queues(task) == 1U)
    {
        return 0U;
    }
        
    return ready_queue_enqueue(&ready_queue[task->priority], task);

}

TCB_t *scheduler_ready_dequeue(Ready_Queue_t *ready_queue)
{
    if(ready_queue == NULL)
    {
        return NULL;
    }

    int32_t i;

    for(i = (int32_t)MAX_PRIORITY - 1; i >= 0; i--)
    {
        if(ready_queue[i].head != NULL)
        {
            return ready_queue_dequeue(&ready_queue[i]);
        }
    }

    return NULL;
}

int32_t scheduler_get_highest_ready_priority(void)
{
    int32_t i;

    for (i = MAX_PRIORITY - 1; i >= 0; i--)
    {
        if (ready_queue[i].head != NULL)
        {
            return i;
        }
    }

    return -1;
}

uint8_t ready_queue_remove(Ready_Queue_t *queue, TCB_t *task)
{
    if (queue == NULL || task == NULL || queue->head == NULL)
    {
        return 0U;
    }

    TCB_t *previous = NULL;
    TCB_t *task_remove = queue->head;

    // Search task to remove
    while (task_remove != NULL)
    {
        if (task_remove == task)
        {
            break;
        }

        previous = task_remove;
        task_remove = task_remove->next;
    }

    // Task not found
    if (task_remove == NULL)
    {
        return 0U;
    }

    // Remove first task
    if (previous == NULL)
    {
        queue->head = task_remove->next;

        // Queue becomes empty
        if (queue->head == NULL)
        {
            queue->tail = NULL;
        }
    }
    else
    {
        // Remove middle or last task
        previous->next = task_remove->next;

        // Update tail if removing last task
        if (task_remove == queue->tail)
        {
            queue->tail = previous;
        }
    }

    // Detach removed task from queue
    task_remove->next = NULL;

    return 1U;
}

static uint8_t ready_queue_contains(Ready_Queue_t *queue, TCB_t *task)
{
    TCB_t *current = NULL;

    if(queue == NULL || task == NULL)
    {
        return 0U;
    }

    current = queue->head;

    while(current != NULL)
    {
        if(current == task)
        {
            return 1U;
        }

        current = current->next;
    }

    return 0U;
}

uint8_t scheduler_task_in_ready_queues(TCB_t *task)
{
    if(task == NULL)
    return 0U;

    uint32_t i;

    for(i=0U;i< MAX_PRIORITY; i++)
    {
        if(ready_queue_contains(&ready_queue[i],task) == 1U)
        {
            return 1U;
        }
    }

    return 0U;
}