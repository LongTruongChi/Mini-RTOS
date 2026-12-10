
#include <errno.h>
#include <stdint.h>
#include <sys/types.h>

extern uint8_t __HeapBase;
extern uint8_t __StackLimit;

caddr_t _sbrk(int incr)
{
    static uint8_t *heap_end = NULL;

    uint8_t *previous_heap_end;
    uintptr_t current;
    uintptr_t heap_limit;

    if (heap_end == NULL)
    {
        heap_end = &__HeapBase;
    }

    previous_heap_end = heap_end;

    if (incr < 0)
    {
        errno = EINVAL;
        return (caddr_t)-1;
    }

    current = (uintptr_t)heap_end;
    heap_limit = (uintptr_t)&__StackLimit;

    if ((current > heap_limit) || ((uintptr_t)incr > (heap_limit - current)))
    {
        errno = ENOMEM;
        return (caddr_t)-1;
    }

    heap_end = (uint8_t *)(current + (uintptr_t)incr);

    return (caddr_t)previous_heap_end;
}
