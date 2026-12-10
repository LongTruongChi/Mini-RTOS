
#ifndef CRITICAL_SECTION_H
#define CRITICAL_SECTION_H

#include <stdint.h>

void taskENTER_CRITICAL(void);
void taskEXIT_CRITICAL(void);

uint8_t task_is_critical(void);

#endif
