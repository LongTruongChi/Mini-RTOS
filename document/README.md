# MiniRTOS – Cortex-M3 Preemptive RTOS

## 1. Overview

MiniRTOS is a lightweight real-time operating system developed from scratch in C to study task management, scheduling, and context switching on ARM Cortex-M3.

The project implements a priority-based scheduler with time slicing, task delay/wakeup, and a Cortex-M3 port using SysTick and PendSV exceptions.

The project is tested using GCC, GDB, and QEMU (`lm3s6965evb`).

## 2. Features

- Task creation and task management
- Priority-based Ready Queue
- Round-robin scheduling for tasks at the same priority
- Task states: READY, RUNNING, BLOCKED, SUSPENDED
- Task delay and automatic wakeup
- Delayed Queue ordered by wakeup tick
- System tick management and tick overflow handling
- Critical section management
- Cortex-M3 context switching
- Initial task stack initialization
- SysTick-based scheduler tick
- PendSV-based context switching

## 3. Architecture

### Core
- Scheduler: task selection and scheduling decisions
- Task: task creation and task state management
- Ready Queue: manages ready tasks
- Delayed Queue: manages blocked tasks waiting for timeout
- Critical Section: protects shared scheduler data

### Cortex-M3 Port
- SysTick: generates periodic system ticks
- PendSV: performs context switching
- Stack initialization: prepares the initial task context
- Context save/restore: preserves and restores CPU registers

## 4. Context Switching

The Cortex-M3 port uses:

- SysTick exception for periodic tick processing
- PendSV exception for deferred context switching
- PSP for task stack management
- MSP for exception handler execution

The context switching sequence:

1. PendSV saves the outgoing task's R4–R11 registers.
2. The scheduler stores the outgoing task's stack pointer.
3. The scheduler selects the next READY task.
4. PendSV restores the incoming task's R4–R11 registers.
5. PSP is updated to the incoming task's stack.
6. Exception return restores the hardware-stacked registers and resumes the task.

## 5. Verification

### Unit Testing

- Scheduler and task management tests: 32/32 passed.
- Task delay and wakeup behavior verified.
- Tick overflow handling verified.

### QEMU Runtime Testing

Target: `lm3s6965evb`  
CPU: ARM Cortex-M3

Observed runtime results:

| Metric | Result |
|---|---:|
| Task1 counter | 336 |
| Task2 counter | 168 |
| System tick count | 3354 |
| Scheduler fault | 0 |

The task execution ratio is approximately 2:1, consistent with the configured delay intervals of 10 ticks and 20 ticks.

### GDB Debugging

Verified:
- Outgoing task stack pointer saving
- Scheduler task selection
- Initial task stack frame
- Cortex-M3 context restoration
- Execution reaching the incoming task entry point

## 6. Build and Run

### Build

Use the ARM GNU Toolchain (`arm-none-eabi-gcc`) to build the firmware with the provided linker script and startup code.

### Run with QEMU

```bash
qemu-system-arm -M lm3s6965evb -cpu cortex-m3 -nographic -kernel firmware.elf
```

### Debug with GDB

Start QEMU with the GDB server enabled:

```bash
qemu-system-arm -M lm3s6965evb -cpu cortex-m3 -nographic -kernel firmware.elf -S -gdb tcp::1234
```

Connect GDB:

```bash
arm-none-eabi-gdb firmware.elf
```

```gdb
target remote :1234
```

## 7. Limitations

- Runtime verification performed on QEMU, not physical hardware.
- The current port targets Cortex-M3.
- Mutex and Semaphore are not implemented in the current project scope.
- This project focuses on core scheduling and context-switching mechanisms rather than full RTOS feature coverage.

## 8. Technologies

- C
- ARM Cortex-M3
- ARM GNU Toolchain
- GNU GDB
- QEMU
- Embedded debugging
- RTOS scheduling and context switching