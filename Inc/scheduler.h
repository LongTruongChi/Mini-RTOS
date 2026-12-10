
#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <stdint.h>
#include "tcb.h"

#define IDLE_TASK_PRIORITY    0U
#define IDLE_TASK_STACK_SIZE  128U

/* System Tick */
extern volatile uint32_t system_tick_count;

/* Scheduling */
void scheduler_schedule(void);
void scheduler_tick(void);
uint8_t scheduler_start(void);
uint8_t scheduler_add_task(TCB_t *task);

/* Task State Management */
void scheduler_block_current_task(void);
uint8_t scheduler_unblock_task(TCB_t *task);

void scheduler_suspend_task(TCB_t *task);
void scheduler_resume_task(TCB_t *task);

TCB_t *scheduler_get_current_task(void);

/* Task Priority Management */
void scheduler_change_priority(TCB_t *task, uint32_t new_priority);

/* Task Delay */
void task_delay(uint32_t ticks);
void scheduler_wakeup_delayed_tasks(void);

uint32_t *scheduler_context_switch(uint32_t *saved_sp);

/* Time Management */
uint8_t scheduler_is_timeout(uint32_t current_tick, uint32_t wakeup_tick);

uint8_t scheduler_is_idle_task(TCB_t *task);

uint8_t scheduler_is_reschedule_required(void);

#ifdef SCHEDULER_TEST
void scheduler_test_reset(void);
uint8_t scheduler_validate_invariants(TCB_t **tasks, uint32_t count);

#endif

#endif
