#ifndef DELAYED_QUEUE_H
#define DELAYED_QUEUE_H

#include <stdint.h>
#include "tcb.h"

typedef struct
{
    TCB_t *head;
    TCB_t *tail;
} Delayed_Queue_t;

extern Delayed_Queue_t delayed_queue;

uint8_t delayed_queue_enqueue(Delayed_Queue_t *queue, TCB_t *task);

TCB_t *delayed_queue_dequeue(Delayed_Queue_t *queue);

uint8_t delayed_queue_remove(Delayed_Queue_t *queue, TCB_t *task);

void delayed_queue_init(Delayed_Queue_t *queue);

#endif