MiniRTOS/
│
├── app/
│   ├── main.c
│   ├── sensor_task.c
│   ├── communication_task.c
│   └── control_task.c
│
├── kernel/
│   ├── rtos.c
│   ├── rtos.h
│   ├── scheduler.c
│   ├── scheduler.h
│   ├── task.c
│   ├── task.h
│   ├── context.c
│   └── context.h
│
├── synchronization/
│   ├── semaphore.c
│   ├── mutex.c
│   └── message_queue.c
│
├── port/
│   ├── cpu_port.c
│   └── timer_port.c
│
├── test/
│   ├── test_scheduler.c
│   ├── test_task.c
│   └── test_sync.c
│
└── README.md