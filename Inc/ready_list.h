#include<stdio.h>

extern void ready_list_add(TCB_t **ready_list, TCB_t *new_task);
extern void ready_list_remove(TCB_t **ready_list, TCB_t *target);