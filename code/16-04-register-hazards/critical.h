#ifndef CRITICAL_H
#define CRITICAL_H

#include <stdint.h>

/* Locks interrupts, and returns how it was before. */
static inline uint32_t critical_begin(void)
{
    uint32_t before;                    /* PRIMASK: 1 if they are locked */

    __asm__ volatile ("mrs %0, primask\n\tcpsid i" : "=r" (before) : : "memory");
    return before;
}

/* Restores the state that critical_begin has returned. */
static inline void critical_end(uint32_t before)
{
    __asm__ volatile ("msr primask, %0" : : "r" (before) : "memory");
}

#endif
