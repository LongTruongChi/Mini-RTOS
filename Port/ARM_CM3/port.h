#ifndef PORT_H
#define PORT_H

#include <stdint.h>
#include "tcb.h"

uint32_t *port_task_stack_init(
    uint32_t *stack_base,
    uint32_t stack_size,
    void (*task_func)(void));

void port_start_first_task(void);

void port_request_context_switch(void);

void port_systick_init(uint32_t tick_hz);

#endif