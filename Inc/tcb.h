
#ifndef TCB_H
#define TCB_H

#include <stdint.h>

#define DEFAULT_TIME_SLICE  10U

typedef enum
{
    TASK_READY,
    TASK_RUNNING,
    TASK_BLOCKED,
    TASK_SUSPENDED
} TaskState_t;

typedef enum
{
    TASK_ID_SENSOR,
    TASK_ID_CONTROL,
    TASK_ID_COMMUNICATION,
    TASK_ID_COUNT
} TaskID_t;

typedef struct TCB
{
    uint32_t task_id;

    uint32_t priority;

    uint32_t time_slice;
    uint32_t remaining_time_slice;

    TaskState_t state;
    TaskState_t state_before_suspend;

    uint32_t wakeup_tick;
    uint8_t is_delayed;
    uint8_t delayed_before_suspend;

    void (*task_func)(void);

    uint32_t *stack_ptr;
    uint32_t stack_size;
    uint32_t *stack_base;
    
    struct TCB *next;
    struct TCB *delay_next;

} TCB_t;

TCB_t *task_create(void (*task_func)(void), uint32_t priority,uint32_t stack_size);
void task_delete(TCB_t *tcb);

#endif
