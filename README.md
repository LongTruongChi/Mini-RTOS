# MiniRTOS – Lightweight Real-Time Operating System

A lightweight Real-Time Operating System (RTOS) developed from scratch in C to explore fundamental RTOS concepts, task scheduling, context switching, and ARM Cortex-M3 architecture.

## Key Features

- Task management and Task Control Block (TCB).
- Priority-based task scheduling.
- Ready and delayed task management.
- Time-slice scheduling.
- Critical section management.
- ARM Cortex-M3 context switching using PendSV and SysTick.
- Context save and restore.
- Idle task management.

## Platform & Tools

- **Language:** C
- **Architecture:** ARM Cortex-M3
- **Emulation:** QEMU (LM3S6965EVB)
- **Compiler:** ARM GCC
- **Debugging:** GDB
- **Host Testing:** GCC (MSYS2)

## Project Structure

```text
MiniRTOS/
├── Core/           # Kernel core and scheduler
├── Inc/            # Kernel headers
├── Port/           # ARM Cortex-M3 port
├── Test/           # Host-based unit tests
|── Document/       # Documentation
└── README.md
```

## Verification

- Host-based unit testing.
- Task scheduling verification.
- Context switching verification using QEMU/GDB.
- Context save/restore validation.
- Runtime behavior verification.

## Objective

This project was built as a practical learning exercise to understand RTOS kernel internals, embedded task scheduling, and low-level ARM Cortex-M3 programming.
