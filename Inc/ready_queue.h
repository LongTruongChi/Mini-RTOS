
#ifndef READY_QUEUE_H
#define READY_QUEUE_H

#include <stdint.h>
#include "tcb.h"

#define MAX_PRIORITY 8U

typedef struct Ready_Queue
{
    TCB_t *head;
    TCB_t *tail;
} Ready_Queue_t;

/* Global Ready Queue array */
extern Ready_Queue_t ready_queue[MAX_PRIORITY];

/* Ready Queue APIs */
uint8_t ready_queue_enqueue(Ready_Queue_t *queue, TCB_t *task);
TCB_t *ready_queue_dequeue(Ready_Queue_t *queue);
uint8_t ready_queue_remove(Ready_Queue_t *queue, TCB_t *task);
void ready_queue_init(Ready_Queue_t *queue_array);

/* Scheduler Ready Queue APIs */
uint8_t scheduler_ready_enqueue(TCB_t *task);
TCB_t *scheduler_ready_dequeue(Ready_Queue_t *queue);
int32_t scheduler_get_highest_ready_priority(void);
uint8_t scheduler_task_in_ready_queues(TCB_t *task);

#endif
