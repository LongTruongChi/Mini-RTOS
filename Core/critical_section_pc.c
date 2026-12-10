#include <stdint.h>
#include "critical_section.h"

static uint32_t critical_nesting = 0U;

void taskENTER_CRITICAL(void)
{
    critical_nesting++;
}

void taskEXIT_CRITICAL(void)
{
    if(critical_nesting > 0U)
    {
        critical_nesting--;
    }
}

uint8_t task_is_critical(void)
{
    return (critical_nesting > 0U) ? 1U : 0U;
}