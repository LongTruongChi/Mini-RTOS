
#include <stdio.h>
#include <assert.h>
#include <stdint.h>

#include "tcb.h"
#include "scheduler.h"
#include "ready_queue.h"
#include "delayed_queue.h"

/* =========================================================
   Task functions
   ========================================================= */

void task_A_func(void) {}
void task_B_func(void) {}
void task_C_func(void) {}

/* =========================================================
   TEST HELPERS
   ========================================================= */

static TCB_t *test_create_add_task(
    void (*task_func)(void),
    uint32_t priority)
{
    TCB_t *task = task_create(task_func, priority, 128U);

    assert(task != NULL);

    printf("\nCREATE TASK DEBUG\n");
    printf("Task pointer = %p\n", (void *)task);
    printf("State = %d\n", (int)task->state);
    printf("Priority = %lu\n", (unsigned long)task->priority);
    printf("is_delayed = %u\n", task->is_delayed);
    printf("delayed_before_suspend = %u\n",
           task->delayed_before_suspend);

    uint8_t result = scheduler_add_task(task);

    printf("scheduler_add_task result = %u\n", result);
    fflush(stdout);

    assert(result == 1U);

    return task;
}

static void test_tick(uint32_t ticks)
{
    uint32_t i;

    for(i = 0U; i < ticks; i++)
    {
        scheduler_tick();
    }
}

static uint32_t test_ready_count(TCB_t *target)
{
    uint32_t i;
    uint32_t count = 0U;

    for(i = 0U; i < MAX_PRIORITY; i++)
    {
        TCB_t *node = ready_queue[i].head;
        uint32_t steps = 0U;

        while(node != NULL)
        {
            assert(steps < 100U);

            if(node == target)
            {
                count++;
            }

            node = node->next;
            steps++;
        }
    }

    return count;
}

static uint32_t test_delayed_count(TCB_t *target)
{
    TCB_t *node = delayed_queue.head;
    uint32_t count = 0U;
    uint32_t steps = 0U;

    while(node != NULL)
    {
        assert(steps < 100U);

        if(node == target)
        {
            count++;
        }

        node = node->delay_next;
        steps++;
    }

    return count;
}

static void test_check_consistency(TCB_t **tasks,
                                   uint32_t count)
{
    uint32_t i;

    for(i = 0U; i < count; i++)
    {
        uint32_t ready_count =
            test_ready_count(tasks[i]);

        uint32_t delayed_count =
            test_delayed_count(tasks[i]);

        switch(tasks[i]->state)
        {
            case TASK_READY:
                assert(ready_count == 1U);
                assert(delayed_count == 0U);
                break;

            case TASK_RUNNING:
                assert(ready_count == 0U);
                assert(delayed_count == 0U);
                break;

            case TASK_BLOCKED:
                assert(ready_count == 0U);

                if(tasks[i]->is_delayed == 1U)
                {
                    assert(delayed_count == 1U);
                }
                else
                {
                    assert(delayed_count == 0U);
                }
                break;

            case TASK_SUSPENDED:
                assert(ready_count == 0U);
                assert(delayed_count == 0U);
                break;

            default:
                assert(0);
                break;
        }
    }

    assert(scheduler_validate_invariants(tasks, count) == 1U);
}

static void test_cleanup(TCB_t **tasks, uint32_t count)
{
    uint32_t i;

    scheduler_test_reset();

    for(i = 0U; i < count; i++)
    {
        task_delete(tasks[i]);
        tasks[i] = NULL;
    }
}

/* =========================================================
   TEST 21:
   Multiple tasks wake up at the same tick
   ========================================================= */

static void test_21(void)
{
    TCB_t *tasks[3];

    scheduler_test_reset();

    tasks[0] = test_create_add_task(task_A_func, 2U);
    tasks[1] = test_create_add_task(task_B_func, 4U);
    tasks[2] = test_create_add_task(task_C_func, 1U);

    /* B delays */
    assert(scheduler_start() == 1U);
    assert(tasks[1]->state == TASK_RUNNING);

    task_delay(5U);
    assert(tasks[1]->state == TASK_BLOCKED);

    scheduler_schedule();

    /* A delays */
    assert(tasks[0]->state == TASK_RUNNING);

    task_delay(5U);
    assert(tasks[0]->state == TASK_BLOCKED);

    scheduler_schedule();

    /* C delays */
    assert(tasks[2]->state == TASK_RUNNING);

    task_delay(5U);
    assert(tasks[2]->state == TASK_BLOCKED);

    scheduler_schedule();

    assert(delayed_queue.head != NULL);
    assert(delayed_queue.tail != NULL);

    /* Advance 5 ticks */
    test_tick(5U);

    assert(system_tick_count == 5U);

    assert(tasks[0]->state == TASK_READY);
    assert(tasks[1]->state == TASK_READY);
    assert(tasks[2]->state == TASK_READY);

    assert(tasks[0]->wakeup_tick == 5U);
    assert(tasks[1]->wakeup_tick == 5U);
    assert(tasks[2]->wakeup_tick == 5U);

    assert(ready_queue[1].head == tasks[2]);
    assert(ready_queue[2].head == tasks[0]);
    assert(ready_queue[4].head == tasks[1]);

    assert(delayed_queue.head == NULL);
    assert(delayed_queue.tail == NULL);

    test_check_consistency(tasks, 3U);
    test_cleanup(tasks, 3U);

    printf("TEST 21 PASSED: Multiple tasks wake up at same tick\n");
}

/* =========================================================
   TEST 22:
   Same priority wakeup order and Round Robin
   ========================================================= */

static void test_22(void)
{
    TCB_t *tasks[3];
    uint32_t i;
    uint32_t slice;

    scheduler_test_reset();

    tasks[0] = test_create_add_task(task_A_func, 2U);
    tasks[1] = test_create_add_task(task_B_func, 2U);
    tasks[2] = test_create_add_task(task_C_func, 2U);

    /* A delays */
    assert(scheduler_start() == 1U);
    assert(tasks[0]->state == TASK_RUNNING);

    task_delay(5U);
    scheduler_schedule();

    /* B delays */
    assert(tasks[1]->state == TASK_RUNNING);

    task_delay(5U);
    scheduler_schedule();

    /* C delays */
    assert(tasks[2]->state == TASK_RUNNING);

    task_delay(5U);
    scheduler_schedule();

    /* All tasks wake at tick 5 */
    test_tick(5U);

    assert(tasks[0]->state == TASK_READY);
    assert(tasks[1]->state == TASK_READY);
    assert(tasks[2]->state == TASK_READY);

    /*
     * Current Delayed Queue inserts equal deadlines
     * before existing entries.
     *
     * Expected wakeup order: C -> B -> A.
     */
    assert(ready_queue[2].head == tasks[2]);
    assert(ready_queue[2].head->next == tasks[1]);
    assert(ready_queue[2].head->next->next == tasks[0]);
    assert(ready_queue[2].tail == tasks[0]);

    /* Start scheduler */
    assert(scheduler_start() == 1U);
    assert(tasks[2]->state == TASK_RUNNING);

    /* Exhaust C's time slice */
    slice = tasks[2]->time_slice;
    assert(slice > 0U);

    for(i = 0U; i < slice; i++)
    {
        scheduler_tick();
    }

    scheduler_schedule();

    /* B must run after C's time slice expires */
    assert(tasks[1]->state == TASK_RUNNING);
    assert(tasks[2]->state == TASK_READY);
    assert(tasks[0]->state == TASK_READY);

    test_check_consistency(tasks, 3U);
    test_cleanup(tasks, 3U);

    printf("TEST 22 PASSED: Same priority wakeup and Round Robin\n");
}

/* =========================================================
   TEST 23:
   Delay current task while another task is READY
   ========================================================= */

static void test_23(void)
{
    TCB_t *tasks[2];

    scheduler_test_reset();

    tasks[0] = test_create_add_task(task_A_func, 4U);
    tasks[1] = test_create_add_task(task_B_func, 2U);

    assert(scheduler_start() == 1U);

    assert(tasks[0]->state == TASK_RUNNING);
    assert(tasks[1]->state == TASK_READY);

    /* A delays */
    task_delay(3U);

    assert(tasks[0]->state == TASK_BLOCKED);
    assert(tasks[1]->state == TASK_READY);

    /* B becomes RUNNING */
    scheduler_schedule();

    assert(tasks[1]->state == TASK_RUNNING);
    assert(tasks[0]->state == TASK_BLOCKED);

    test_check_consistency(tasks, 2U);

    /* Advance 3 ticks */
    test_tick(3U);

    assert(tasks[0]->state == TASK_READY);
    assert(tasks[1]->state == TASK_RUNNING);

    /* A has higher priority, so it must preempt B */
    scheduler_schedule();

    assert(tasks[0]->state == TASK_RUNNING);
    assert(tasks[1]->state == TASK_READY);

    test_check_consistency(tasks, 2U);
    test_cleanup(tasks, 2U);

    printf("TEST 23 PASSED: Delay with another READY task\n");
}

/* =========================================================
   TEST 24:
   Queue consistency across task transitions
   ========================================================= */

static void test_24(void)
{
    TCB_t *tasks[3];

    scheduler_test_reset();

    tasks[0] = test_create_add_task(task_A_func, 4U);
    tasks[1] = test_create_add_task(task_B_func, 3U);
    tasks[2] = test_create_add_task(task_C_func, 2U);

    assert(scheduler_start() == 1U);
    assert(tasks[0]->state == TASK_RUNNING);

    test_check_consistency(tasks, 3U);

    /* A: RUNNING -> BLOCKED */
    scheduler_block_current_task();

    assert(tasks[0]->state == TASK_BLOCKED);

    scheduler_schedule();

    assert(tasks[1]->state == TASK_RUNNING);

    test_check_consistency(tasks, 3U);

    /* Unblock A */
    assert(scheduler_unblock_task(tasks[0]) == 1U);

    assert(tasks[0]->state == TASK_READY);

    scheduler_schedule();

    assert(tasks[0]->state == TASK_RUNNING);
    assert(tasks[1]->state == TASK_READY);

    test_check_consistency(tasks, 3U);

    /* Suspend B */
    scheduler_suspend_task(tasks[1]);

    assert(tasks[1]->state == TASK_SUSPENDED);

    test_check_consistency(tasks, 3U);

    /* Resume B */
    scheduler_resume_task(tasks[1]);

    assert(tasks[1]->state == TASK_READY);

    test_check_consistency(tasks, 3U);

    /* A delays */
    task_delay(3U);

    assert(tasks[0]->state == TASK_BLOCKED);

    scheduler_schedule();

    assert(tasks[1]->state == TASK_RUNNING);

    test_check_consistency(tasks, 3U);

    /* Suspend A while delayed */
    scheduler_suspend_task(tasks[0]);

    assert(tasks[0]->state == TASK_SUSPENDED);

    test_check_consistency(tasks, 3U);

    /* Resume A before timeout */
    scheduler_resume_task(tasks[0]);

    assert(tasks[0]->state == TASK_BLOCKED);
    assert(tasks[0]->is_delayed == 1U);

    test_check_consistency(tasks, 3U);

    /* Timeout */
    test_tick(3U);

    assert(tasks[0]->state == TASK_READY);
    assert(tasks[0]->is_delayed == 0U);

    test_check_consistency(tasks, 3U);

    /* A has higher priority than B */
    scheduler_schedule();

    assert(tasks[0]->state == TASK_RUNNING);

    test_check_consistency(tasks, 3U);
    test_cleanup(tasks, 3U);

    printf("TEST 24 PASSED: Queue consistency across transitions\n");
}


/* =========================================================
   TEST 25:
   Invalid task creation and scheduler_add_task
   ========================================================= */

static void test_25(void)
{
    TCB_t *task = NULL;

    scheduler_test_reset();

    /* Invalid task creation */
    assert(task_create(NULL, 2U, 128U) == NULL);
    assert(task_create(task_A_func, MAX_PRIORITY, 128U) == NULL);
    assert(task_create(task_A_func, 2U, 0U) == NULL);

    /* NULL task */
    assert(scheduler_add_task(NULL) == 0U);

    /* Valid task */
    task = task_create(task_A_func, 2U, 128U);
    assert(task != NULL);

    /* First insertion must succeed */
    assert(scheduler_add_task(task) == 1U);

    /* Duplicate insertion must fail */
    assert(scheduler_add_task(task) == 0U);

    /* Task must remain READY and appear exactly once */
    assert(task->state == TASK_READY);
    assert(test_ready_count(task) == 1U);
    assert(test_delayed_count(task) == 0U);

    /* Validate Scheduler invariants */
    {
        TCB_t *tasks[] = {task};

        assert(scheduler_validate_invariants(tasks, 1U) == 1U);
    }

    scheduler_test_reset();
    task_delete(task);

    printf("TEST 25 PASSED: Invalid task creation and add task\n");
}


/* =========================================================
   TEST 26:
   Invalid scheduler_unblock_task operations
   ========================================================= */

static void test_26(void)
{
    TCB_t *tasks[3];

    scheduler_test_reset();

    tasks[0] = test_create_add_task(task_A_func, 4U);
    tasks[1] = test_create_add_task(task_B_func, 3U);
    tasks[2] = test_create_add_task(task_C_func, 2U);

    /* NULL task */
    assert(scheduler_unblock_task(NULL) == 0U);

    /* Start scheduler: A becomes RUNNING */
    assert(scheduler_start() == 1U);
    assert(tasks[0]->state == TASK_RUNNING);

    /* Unblock READY task B */
    assert(scheduler_unblock_task(tasks[1]) == 0U);

    /* Unblock RUNNING task A */
    assert(scheduler_unblock_task(tasks[0]) == 0U);

    /* Block A */
    scheduler_block_current_task();

    assert(tasks[0]->state == TASK_BLOCKED);

    /* Unblock A successfully */
    assert(scheduler_unblock_task(tasks[0]) == 1U);
    assert(tasks[0]->state == TASK_READY);

    /* Suspend B */
    scheduler_suspend_task(tasks[1]);

    assert(tasks[1]->state == TASK_SUSPENDED);

    /* Unblock SUSPENDED task B */
    assert(scheduler_unblock_task(tasks[1]) == 0U);

    /* Check invariants */
    test_check_consistency(tasks, 3U);

    test_cleanup(tasks, 3U);

    printf("TEST 26 PASSED: Invalid unblock operations\n");
}


/* =========================================================
   TEST 27:
   Invalid scheduler_resume_task operations
   ========================================================= */

static void test_27(void)
{
    TCB_t *tasks[3];

    scheduler_test_reset();

    tasks[0] = test_create_add_task(task_A_func, 4U);
    tasks[1] = test_create_add_task(task_B_func, 3U);
    tasks[2] = test_create_add_task(task_C_func, 2U);

    /* NULL task: must be ignored */
    scheduler_resume_task(NULL);

    /* Start scheduler */
    assert(scheduler_start() == 1U);
    assert(tasks[0]->state == TASK_RUNNING);

    /* Resume READY task */
    scheduler_resume_task(tasks[1]);
    assert(tasks[1]->state == TASK_READY);

    /* Resume RUNNING task */
    scheduler_resume_task(tasks[0]);
    assert(tasks[0]->state == TASK_RUNNING);

    /* Block A */
    scheduler_block_current_task();
    assert(tasks[0]->state == TASK_BLOCKED);

    /* Resume BLOCKED task: must be ignored */
    scheduler_resume_task(tasks[0]);
    assert(tasks[0]->state == TASK_BLOCKED);

    /* Suspend B */
    scheduler_suspend_task(tasks[1]);
    assert(tasks[1]->state == TASK_SUSPENDED);

    /* Resume SUSPENDED task successfully */
    scheduler_resume_task(tasks[1]);
    assert(tasks[1]->state == TASK_READY);

    /* Check invariants */
    test_check_consistency(tasks, 3U);

    test_cleanup(tasks, 3U);

    printf("TEST 27 PASSED: Invalid resume operations\n");
}

/* =========================================================
   TEST 28:
   Resume delayed task after timeout expires
   ========================================================= */

static void test_28(void)
{
    TCB_t *tasks[2];

    scheduler_test_reset();

    tasks[0] = test_create_add_task(task_A_func, 4U);
    tasks[1] = test_create_add_task(task_B_func, 2U);

    assert(scheduler_start() == 1U);
    assert(tasks[0]->state == TASK_RUNNING);

    /* A delays for 3 ticks */
    task_delay(3U);

    assert(tasks[0]->state == TASK_BLOCKED);
    assert(tasks[0]->is_delayed == 1U);

    scheduler_schedule();

    assert(tasks[1]->state == TASK_RUNNING);

    /* Suspend A while delayed */
    scheduler_suspend_task(tasks[0]);

    assert(tasks[0]->state == TASK_SUSPENDED);
    assert(tasks[0]->delayed_before_suspend == 1U);

    /* Advance beyond timeout while A is suspended */
    test_tick(3U);

    assert(system_tick_count == 3U);
    assert(tasks[0]->state == TASK_SUSPENDED);

    /* Resume A after timeout */
    scheduler_resume_task(tasks[0]);

    assert(tasks[0]->state == TASK_READY);
    assert(tasks[0]->is_delayed == 0U);
    assert(tasks[0]->delayed_before_suspend == 0U);
    assert(test_ready_count(tasks[0]) == 1U);
    assert(test_delayed_count(tasks[0]) == 0U);

    test_check_consistency(tasks, 2U);

    /* A has higher priority and must preempt B */
    scheduler_schedule();

    assert(tasks[0]->state == TASK_RUNNING);
    assert(tasks[1]->state == TASK_READY);

    test_cleanup(tasks, 2U);

    printf("TEST 28 PASSED: Resume delayed task after timeout\n");
}


static void test_29(void)
{
    TCB_t *tasks[2];

    scheduler_test_reset();

    tasks[0] = test_create_add_task(task_A_func, 4U);
    tasks[1] = test_create_add_task(task_B_func, 2U);

    assert(scheduler_start() == 1U);

    task_delay(3U);

    assert(tasks[0]->state == TASK_BLOCKED);

    scheduler_schedule();

    assert(tasks[1]->state == TASK_RUNNING);

    scheduler_suspend_task(tasks[0]);

    assert(tasks[0]->state == TASK_SUSPENDED);
    assert(tasks[0]->delayed_before_suspend == 1U);

    test_tick(3U);

    assert(tasks[0]->state == TASK_SUSPENDED);

    scheduler_resume_task(tasks[0]);

    assert(tasks[0]->state == TASK_READY);
    assert(tasks[0]->is_delayed == 0U);
    assert(tasks[0]->delayed_before_suspend == 0U);

    test_check_consistency(tasks, 2U);

    scheduler_schedule();

    assert(tasks[0]->state == TASK_RUNNING);

    test_cleanup(tasks, 2U);

    printf("TEST 29 PASSED: Resume delayed task after timeout\n");
}


static void test_30(void)
{
    TCB_t *task;

    scheduler_test_reset();

    task = test_create_add_task(task_A_func, 3U);

    assert(scheduler_start() == 1U);

    /* Delay 0 ticks */
    task_delay(0U);

    assert(task->state == TASK_RUNNING);
    assert(task->is_delayed == 0U);
    assert(delayed_queue.head == NULL);

    /* Invalid delay: half-range boundary */
    task_delay(0x80000000U);

    assert(task->state == TASK_RUNNING);
    assert(task->is_delayed == 0U);
    assert(delayed_queue.head == NULL);

    {
        TCB_t *tasks[] = {task};
        test_check_consistency(tasks, 1U);
    }

    test_cleanup(&task, 1U);

    printf("TEST 30 PASSED: Task Delay boundary conditions\n");
}


/* =========================================================
   TEST 31:
   Change Priority in READY, RUNNING and BLOCKED states
   ========================================================= */

static void test_31(void)
{
    TCB_t *tasks[3];

    scheduler_test_reset();

    tasks[0] = test_create_add_task(task_A_func, 4U);
    tasks[1] = test_create_add_task(task_B_func, 3U);
    tasks[2] = test_create_add_task(task_C_func, 2U);

    /* Start scheduler: A becomes RUNNING */
    assert(scheduler_start() == 1U);
    assert(tasks[0]->state == TASK_RUNNING);

    /* -----------------------------------------------------
       Case 1: Change priority of READY task B
       Priority: 3 -> 5
       ----------------------------------------------------- */

    scheduler_change_priority(tasks[1], 5U);

    assert(tasks[1]->priority == 5U);
    assert(tasks[1]->state == TASK_READY);

    assert(test_ready_count(tasks[1]) == 1U);
    assert(test_ready_count(tasks[1]) == 1U);

    assert(ready_queue[3].head != tasks[1]);
    assert(ready_queue[5].head == tasks[1]);

    test_check_consistency(tasks, 3U);

    /* B has higher priority and must preempt A */
    scheduler_schedule();

    assert(tasks[1]->state == TASK_RUNNING);
    assert(tasks[0]->state == TASK_READY);

    /* -----------------------------------------------------
       Case 2: Change priority of RUNNING task B
       Priority: 5 -> 1
       ----------------------------------------------------- */

    scheduler_change_priority(tasks[1], 1U);

    assert(tasks[1]->priority == 1U);
    assert(tasks[1]->state == TASK_RUNNING);

    test_check_consistency(tasks, 3U);

    /* -----------------------------------------------------
       Case 3: Change priority of BLOCKED task B
       Priority: 1 -> 6
       ----------------------------------------------------- */

    task_delay(3U);

    assert(tasks[1]->state == TASK_BLOCKED);
    assert(tasks[1]->is_delayed == 1U);

    scheduler_schedule();

    assert(tasks[0]->state == TASK_RUNNING);

    scheduler_change_priority(tasks[1], 6U);

    assert(tasks[1]->priority == 6U);
    assert(tasks[1]->state == TASK_BLOCKED);
    assert(tasks[1]->is_delayed == 1U);

    assert(test_delayed_count(tasks[1]) == 1U);

    test_check_consistency(tasks, 3U);

    /* B wakes up with new priority */
    test_tick(3U);

    assert(tasks[1]->state == TASK_READY);
    assert(test_ready_count(tasks[1]) == 1U);
    assert(ready_queue[6].head == tasks[1]);

    test_check_consistency(tasks, 3U);

    /* B must preempt A */
    scheduler_schedule();

    assert(tasks[1]->state == TASK_RUNNING);
    assert(tasks[0]->state == TASK_READY);

    test_check_consistency(tasks, 3U);

    test_cleanup(tasks, 3U);

    printf("TEST 31 PASSED: Change Priority across task states\n");
}


/* =========================================================
   TEST 32:
   Ready Queue and Delayed Queue boundary conditions
   ========================================================= */

static void test_32(void)
{
    TCB_t *task;

    scheduler_test_reset();

    task = task_create(task_A_func, 2U, 128U);

    assert(task != NULL);
    assert(task->state == TASK_READY);

    /* -----------------------------------------------------
       Ready Queue
       ----------------------------------------------------- */

    /* Dequeue empty queue */
    assert(ready_queue_dequeue(&ready_queue[0]) == NULL);

    /* Remove task that does not exist */
    assert(ready_queue_remove(&ready_queue[2], task) == 0U);

    /* Invalid arguments */
    assert(ready_queue_enqueue(&ready_queue[2], NULL) == 0U);
    assert(ready_queue_enqueue(NULL, task) == 0U);

    /* -----------------------------------------------------
       Delayed Queue
       ----------------------------------------------------- */

    /* Dequeue empty queue */
    assert(delayed_queue_dequeue(&delayed_queue) == NULL);

    /* Remove task that does not exist */
    assert(delayed_queue_remove(&delayed_queue, task) == 0U);

    /* Invalid arguments */
    assert(delayed_queue_enqueue(&delayed_queue, NULL) == 0U);
    assert(delayed_queue_enqueue(NULL, task) == 0U);

    /* Queue must remain empty */
    assert(ready_queue[2].head == NULL);
    assert(ready_queue[2].tail == NULL);

    assert(delayed_queue.head == NULL);
    assert(delayed_queue.tail == NULL);

    task_delete(task);

    printf("TEST 32 PASSED: Queue boundary conditions\n");
}

/* =========================================================
   MAIN
   ========================================================= */

int main(void)
{
    ready_queue_init(ready_queue);
    delayed_queue_init(&delayed_queue);

    printf("\nSTART ADDITIONAL SCHEDULER TESTS\n");

    test_21();
    test_22();
    test_23();
    test_24();
    test_25();
    test_26();
    test_27();
    test_28();
    test_29();
    test_30();
    test_31();
    test_32();

    printf("\nALL ADDITIONAL TESTS PASSED: 21-32\n");

    return 0;
}
