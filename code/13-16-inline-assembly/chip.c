#include <stdint.h>

/* Sleep until an interrupt comes. */
void wait_for_interrupt(void)
{
    __asm__ volatile ("wfi" : : : "memory");
}

/* Switch interrupts off. Returns the state before that. */
uint32_t interrupts_off(void)
{
    uint32_t before;

    __asm__ volatile ("mrs %0, primask\n\t"
                      "cpsid i"
                      : "=r" (before)
                      :
                      : "memory");
    return before;
}

/* Bring back the old state. */
void interrupts_restore(uint32_t before)
{
    __asm__ volatile ("msr primask, %0" : : "r" (before) : "memory");
}
