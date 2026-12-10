#include <stdio.h>
#include <assert.h>
#include <stdint.h>

#include "tcb.h"
#include "scheduler.h"
#include "ready_queue.h"
#include "delayed_queue.h"

/* Task functions */
void task_A_func(void) {}
void task_B_func(void) {}
void task_C_func(void) {}
void task_D_func(void) {}
void task_E_func(void) {}
void task_F_func(void) {}
void task_G_func(void) {}
void task_H_func(void) {}

/*
 * This test file is for PC simulation.
 * Build with -DSCHEDULER_TEST and critical_section_pc.c.
 */

int main(void)
{
    TCB_t *task_A;
    TCB_t *task_B;
    TCB_t *task_C;
    TCB_t *task_D;
    TCB_t *task_E;
    TCB_t *task_F;
    TCB_t *task_G;
    TCB_t *task_H;

    /* Initialize queues */
    ready_queue_init(ready_queue);
    delayed_queue_init(&delayed_queue);

    /* Create initial tasks */
    task_A = task_create(task_A_func, 2U, 128U);
    task_B = task_create(task_B_func, 5U, 128U);
    task_C = task_create(task_C_func, 5U, 128U);
    task_D = task_create(task_D_func, 7U, 128U);
    task_E = task_create(task_E_func, 7U, 128U);

    assert(task_A != NULL);
    assert(task_B != NULL);
    assert(task_C != NULL);
    assert(task_D != NULL);
    assert(task_E != NULL);

    /* =========================================================
       TEST 1: Ready Queue initialization and insertion
       ========================================================= */
    assert(scheduler_add_task(task_A) == 1U);
    assert(scheduler_add_task(task_B) == 1U);
    assert(scheduler_add_task(task_C) == 1U);

    assert(scheduler_get_highest_ready_priority() == 5);

    assert(ready_queue[2].head == task_A);
    assert(ready_queue[2].tail == task_A);

    assert(ready_queue[5].head == task_B);
    assert(ready_queue[5].tail == task_C);
    assert(task_B->next == task_C);
    assert(task_C->next == NULL);

    assert(task_A->state == TASK_READY);
    assert(task_B->state == TASK_READY);
    assert(task_C->state == TASK_READY);

    /* Duplicate insertion must be rejected */
    assert(scheduler_add_task(task_A) == 0U);

    printf("TEST 1 PASSED: Ready Queue initialization and insertion\n");

    /* =========================================================
       TEST 2: Highest priority task selection
       ========================================================= */
    assert(scheduler_start() == 1U);

    assert(task_B->state == TASK_RUNNING);
    assert(task_A->state == TASK_READY);
    assert(task_C->state == TASK_READY);

    assert(ready_queue[5].head == task_C);
    assert(ready_queue[5].tail == task_C);

    printf("TEST 2 PASSED: Highest priority task selected\n");

    /* =========================================================
       TEST 3: Higher priority preemption
       ========================================================= */
    assert(scheduler_add_task(task_D) == 1U);
    scheduler_schedule();

    assert(task_D->state == TASK_RUNNING);
    assert(task_B->state == TASK_READY);
    assert(task_C->state == TASK_READY);
    assert(task_A->state == TASK_READY);

    printf("TEST 3 PASSED: Higher priority preemption\n");

    /* =========================================================
       TEST 4: Round Robin scheduling
       ========================================================= */
    assert(scheduler_add_task(task_E) == 1U);
    scheduler_schedule();

    assert(task_D->state == TASK_RUNNING);
    assert(task_E->state == TASK_READY);

    task_D->remaining_time_slice = 0U;
    scheduler_tick();
    scheduler_schedule();

    assert(task_D->state == TASK_READY);
    assert(task_E->state == TASK_RUNNING);

    printf("TEST 4 PASSED: Round Robin scheduling\n");

    /* =========================================================
       TEST 5: Task Delay and Wakeup
       ========================================================= */
    assert(task_E->state == TASK_RUNNING);

    task_delay(3U);

    assert(task_E->state == TASK_BLOCKED);
    assert(task_E->is_delayed == 1U);
    assert(delayed_queue.head == task_E);
    assert(delayed_queue.tail == task_E);

    printf("E entered Delayed Queue\n");

    scheduler_schedule();
    assert(task_D->state == TASK_RUNNING);

    scheduler_tick();
    assert(task_E->state == TASK_BLOCKED);

    scheduler_tick();
    assert(task_E->state == TASK_BLOCKED);

    scheduler_tick();
    assert(task_E->state == TASK_READY);
    assert(task_E->is_delayed == 0U);
    assert(delayed_queue.head == NULL);
    assert(delayed_queue.tail == NULL);

    printf("TEST 5 PASSED: Task Delay and Wakeup\n");

    /* =========================================================
       TEST 6A: Suspend/Resume READY task
       ========================================================= */
    scheduler_suspend_task(task_A);

    assert(task_A->state == TASK_SUSPENDED);
    assert(ready_queue[2].head == NULL);
    assert(ready_queue[2].tail == NULL);

    scheduler_resume_task(task_A);

    assert(task_A->state == TASK_READY);
    assert(ready_queue[2].head == task_A);
    assert(ready_queue[2].tail == task_A);

    printf("TEST 6A PASSED: Suspend/Resume READY task\n");

    /* =========================================================
       TEST 6B: Suspend/Resume BLOCKED task
       ========================================================= */
    assert(task_D->state == TASK_RUNNING);

    task_delay(5U);

    assert(task_D->state == TASK_BLOCKED);
    assert(task_D->is_delayed == 1U);

    scheduler_schedule();
    assert(task_E->state == TASK_RUNNING);

    scheduler_suspend_task(task_D);

    assert(task_D->state == TASK_SUSPENDED);
    assert(task_D->delayed_before_suspend == 1U);
    assert(delayed_queue.head != task_D);

    scheduler_resume_task(task_D);

    assert(task_D->state == TASK_BLOCKED);
    assert(task_D->is_delayed == 1U);
    assert(delayed_queue.head == task_D);
    assert(delayed_queue.tail == task_D);

    printf("TEST 6B PASSED: Suspend/Resume BLOCKED task\n");

    /* =========================================================
       TEST 7: Resume after delay timeout
       ========================================================= */
    scheduler_suspend_task(task_D);

    assert(task_D->state == TASK_SUSPENDED);
    assert(task_D->delayed_before_suspend == 1U);

    scheduler_tick();
    scheduler_tick();
    scheduler_tick();
    scheduler_tick();
    scheduler_tick();

    assert(task_D->state == TASK_SUSPENDED);
    assert(task_D->delayed_before_suspend == 1U);

    scheduler_resume_task(task_D);

    assert(task_D->state == TASK_READY);
    assert(task_D->is_delayed == 0U);
    assert(ready_queue[7].head == task_D);
    assert(ready_queue[7].tail == task_D);

    printf("TEST 7 PASSED: Resume after delay timeout\n");

    /* =========================================================
       TEST 8: Generic Block / Unblock
       ========================================================= */
    assert(task_E->state == TASK_RUNNING);

    scheduler_block_current_task();

    assert(task_E->state == TASK_BLOCKED);
    assert(task_E->is_delayed == 0U);
    assert(delayed_queue.head == NULL);
    assert(delayed_queue.tail == NULL);

    scheduler_schedule();
    assert(task_D->state == TASK_RUNNING);

    assert(scheduler_unblock_task(task_E) == 1U);

    assert(task_E->state == TASK_READY);
    assert(task_E->is_delayed == 0U);
    assert(ready_queue[7].head == task_E);
    assert(ready_queue[7].tail == task_E);

    printf("TEST 8 PASSED: Generic Block / Unblock\n");

    /* =========================================================
       TEST 9: Change Priority of READY task
       ========================================================= */
    assert(task_A->state == TASK_READY);
    assert(task_A->priority == 2U);
    assert(ready_queue[2].head == task_A);
    assert(ready_queue[2].tail == task_A);

    scheduler_change_priority(task_A, 6U);

    assert(task_A->priority == 6U);
    assert(task_A->state == TASK_READY);
    assert(ready_queue[2].head == NULL);
    assert(ready_queue[2].tail == NULL);
    assert(ready_queue[6].head == task_A);
    assert(ready_queue[6].tail == task_A);
    assert(task_A->next == NULL);

    printf("TEST 9 PASSED: Change Priority of READY task\n");

    /* =========================================================
       TEST 10: Change Priority of RUNNING task
       ========================================================= */
    assert(task_D->state == TASK_RUNNING);
    assert(task_D->priority == 7U);

    scheduler_change_priority(task_D, 4U);

    assert(task_D->state == TASK_RUNNING);
    assert(task_D->priority == 4U);
    assert(ready_queue[4].head == NULL);
    assert(ready_queue[4].tail == NULL);

    printf("TEST 10 PASSED: Change Priority of RUNNING task\n");

    /* =========================================================
       TEST 11: Change Priority of BLOCKED task
       ========================================================= */
    scheduler_block_current_task();
    assert(task_D->state == TASK_BLOCKED);

    scheduler_schedule();
    assert(task_E->state == TASK_RUNNING);

    task_delay(10U);

    assert(task_E->state == TASK_BLOCKED);
    assert(task_E->is_delayed == 1U);

    scheduler_change_priority(task_E, 3U);

    assert(task_E->priority == 3U);
    assert(task_E->state == TASK_BLOCKED);
    assert(task_E->is_delayed == 1U);
    assert(delayed_queue.head == task_E);
    assert(delayed_queue.tail == task_E);

    printf("TEST 11 PASSED: Change Priority of BLOCKED task\n");

    /* =========================================================
       TEST 12: Higher Priority Preemption after Unblock
       ========================================================= */
    scheduler_test_reset();

    /* The reset detached the old test tasks from all scheduler queues. */
    task_delete(task_A);
    task_delete(task_B);
    task_delete(task_C);
    task_delete(task_D);
    task_delete(task_E);

    task_F = task_create(task_F_func, 3U, 128U);
    task_G = task_create(task_G_func, 4U, 128U);

    assert(task_F != NULL);
    assert(task_G != NULL);

    assert(scheduler_add_task(task_F) == 1U);
    assert(scheduler_add_task(task_G) == 1U);

    assert(scheduler_start() == 1U);
    assert(task_G->state == TASK_RUNNING);
    assert(task_F->state == TASK_READY);

    scheduler_block_current_task();
    assert(task_G->state == TASK_BLOCKED);

    scheduler_schedule();
    assert(task_F->state == TASK_RUNNING);

    assert(scheduler_unblock_task(task_G) == 1U);
    assert(task_G->state == TASK_READY);
    assert(task_F->state == TASK_RUNNING);

    scheduler_schedule();

    assert(task_G->state == TASK_RUNNING);
    assert(task_F->state == TASK_READY);

    printf("TEST 12 PASSED: Higher Priority Preemption after Unblock\n");

    /* =========================================================
       TEST 13: scheduler_add_task(NULL)
       ========================================================= */
    scheduler_test_reset();
    task_delete(task_F);
    task_delete(task_G);

    assert(scheduler_add_task(NULL) == 0U);

    printf("TEST 13 PASSED: Reject NULL task\n");

    /* =========================================================
       TEST 14: task_create invalid arguments
       ========================================================= */
    assert(task_create(NULL, 1U, 128U) == NULL);
    assert(task_create(task_H_func, MAX_PRIORITY, 128U) == NULL);
    assert(task_create(task_H_func, 1U, 0U) == NULL);

    printf("TEST 14 PASSED: Reject invalid task creation arguments\n");

    /* =========================================================
       TEST 15: Reject task with invalid priority on insertion
       ========================================================= */
    task_H = task_create(task_H_func, 2U, 128U);
    assert(task_H != NULL);

    task_H->priority = MAX_PRIORITY;
    assert(scheduler_add_task(task_H) == 0U);
    assert(task_H->state == TASK_READY);
    assert(scheduler_get_highest_ready_priority() == -1);

    task_delete(task_H);
    scheduler_test_reset();

    printf("TEST 15 PASSED: Reject invalid task priority on insertion\n");

    /* =========================================================
       TEST 16: Reject unblock of a non-BLOCKED task
       ========================================================= */
    task_H = task_create(task_H_func, 3U, 128U);
    assert(task_H != NULL);
    assert(scheduler_add_task(task_H) == 1U);

    assert(scheduler_unblock_task(task_H) == 0U);
    assert(task_H->state == TASK_READY);
    assert(ready_queue[3].head == task_H);
    assert(ready_queue[3].tail == task_H);

    scheduler_test_reset();
    task_delete(task_H);

    printf("TEST 16 PASSED: Reject unblock of non-BLOCKED task\n");

    /* =========================================================
       TEST 17: Reject invalid Task Delay values
       ========================================================= */
    task_H = task_create(task_H_func, 3U, 128U);
    assert(task_H != NULL);
    assert(scheduler_add_task(task_H) == 1U);
    assert(scheduler_start() == 1U);
    assert(task_H->state == TASK_RUNNING);

    task_delay(0U);

    assert(task_H->state == TASK_RUNNING);
    assert(task_H->is_delayed == 0U);
    assert(delayed_queue.head == NULL);

    task_delay(0x80000000U);

    assert(task_H->state == TASK_RUNNING);
    assert(task_H->is_delayed == 0U);
    assert(delayed_queue.head == NULL);

    scheduler_test_reset();
    task_delete(task_H);

    printf("TEST 17 PASSED: Reject invalid Task Delay values\n");

    /* =========================================================
       TEST 18: Repeated Suspend/Resume and NULL arguments
       ========================================================= */
    task_H = task_create(task_H_func, 2U, 128U);
    assert(task_H != NULL);
    assert(scheduler_add_task(task_H) == 1U);

    scheduler_suspend_task(NULL);
    scheduler_resume_task(NULL);

    scheduler_suspend_task(task_H);
    assert(task_H->state == TASK_SUSPENDED);

    /* Suspending an already suspended task must not change it. */
    scheduler_suspend_task(task_H);
    assert(task_H->state == TASK_SUSPENDED);

    scheduler_resume_task(task_H);
    assert(task_H->state == TASK_READY);

    /* Resuming an already READY task must not duplicate it. */
    scheduler_resume_task(task_H);
    assert(task_H->state == TASK_READY);
    assert(ready_queue[2].head == task_H);
    assert(ready_queue[2].tail == task_H);
    assert(task_H->next == NULL);

    scheduler_test_reset();
    task_delete(task_H);

    printf("TEST 18 PASSED: Repeated Suspend/Resume and NULL arguments\n");

    /* =========================================================
       TEST 19: Reject invalid priority change
       ========================================================= */
    task_H = task_create(task_H_func, 2U, 128U);
    assert(task_H != NULL);
    assert(scheduler_add_task(task_H) == 1U);

    scheduler_change_priority(task_H, MAX_PRIORITY);

    assert(task_H->priority == 2U);
    assert(task_H->state == TASK_READY);
    assert(ready_queue[2].head == task_H);
    assert(ready_queue[2].tail == task_H);
    assert(ready_queue[7].head == NULL);
    assert(ready_queue[7].tail == NULL);

    scheduler_test_reset();
    task_delete(task_H);

    printf("TEST 19 PASSED: Reject invalid priority change\n");

  /* =========================================================
   TEST 20: Tick counter overflow during Task Delay
   ========================================================= */

   /* Step 1: Create task */
   task_H = task_create(task_H_func, 3U, 128U);
   assert(task_H != NULL);

   /* Step 2: Add task */
   assert(scheduler_add_task(task_H) == 1U);

   /* Step 3: Set tick counter near overflow */
   system_tick_count = UINT32_MAX - 1U;

   /* Step 4: Start scheduler */
   assert(scheduler_start() == 1U);
   assert(task_H->state == TASK_RUNNING);

   /* Step 5: Delay task */
   task_delay(3U);

   assert(task_H->state == TASK_BLOCKED);
   assert(task_H->wakeup_tick == 1U);
   assert(task_H->is_delayed == 1U);

   /* Step 6: Schedule */
   scheduler_schedule();

   /* Step 7: Tick 1 -> UINT32_MAX */
   scheduler_tick();

   assert(system_tick_count == UINT32_MAX);
   assert(task_H->state == TASK_BLOCKED);

   /* Step 8: Tick 2 -> 0 */
   scheduler_tick();

   assert(system_tick_count == 0U);
   assert(task_H->state == TASK_BLOCKED);

   /* Step 9: Tick 3 -> 1 */
   scheduler_tick();

   /* Final assertions */
   assert(system_tick_count == 1U);
   assert(task_H->state == TASK_READY);
   assert(task_H->is_delayed == 0U);

   assert(ready_queue[3].head == task_H);
   assert(ready_queue[3].tail == task_H);

   assert(delayed_queue.head == NULL);
   assert(delayed_queue.tail == NULL);

   /* Step 10: Cleanup */
   scheduler_test_reset();
   task_delete(task_H);

   printf("TEST 20 PASSED: Tick counter overflow during Task Delay\n");

   printf("\nALL 20 TESTS PASSED!\n");

   return 0;
}
