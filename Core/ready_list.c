#include<stdio.h>
#include<stdlib.h>
#include "tcb.h"

void ready_list_add(TCB_t **ready_list, TCB_t *new_task)
{
    if (ready_list == NULL || new_task == NULL)
    {
        return;
    }

    new_task->next = NULL;

    if (*ready_list == NULL)
    {
        *ready_list = new_task;
        return;
    }

    TCB_t *current = *ready_list;

    while (current->next != NULL)
    {
        current = current->next;
    }
    
    current->next = new_task;
}

void ready_list_remove(TCB_t **ready_list, TCB_t *target)
{
    if (ready_list == NULL || target == NULL)
    {
        return;
    }

    if (*ready_list == NULL)
    {
        return;
    }

    // Case 1: Target is first node
    if (target == *ready_list)
    {
        *ready_list = target->next;
        target->next = NULL;
        return;
    }

    // Case 2: Target is not first node
    TCB_t *current = *ready_list;

    while(current->next != target || current->next != NULL)
    {
        current = current->next;
    }

    if(current->next == NULL)
    {
        return;
    }

    //Remove
    current->next = target->next;
    target->next = NULL;
    
}