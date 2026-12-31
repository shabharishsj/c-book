#include "nvic.h"
#include "say.h"

/* Locks everything from this priority on. Returns how it was before. */
static uint32_t lock_from(uint32_t priority)
{
    uint32_t before = 0;

    __asm__ volatile ("mrs %0, basepri" : "=r" (before));
    __asm__ volatile ("msr basepri_max, %0\n\tisb" : : "r" (priority) : "memory");
    return before;
}

static void unlock(uint32_t before)
{
    __asm__ volatile ("msr basepri, %0\n\tisb" : : "r" (before) : "memory");
}

void timer0(void);
void timer0(void)
{
    say("  emergency (priority 0)\n");
}

void timer1(void);
void timer1(void)
{
    say("  log (priority 128)\n");
}

int main(void)
{
    uint32_t before = 0;

    nvic_priority(8, 0);
    nvic_priority(9, 128);
    nvic_enable(8);
    nvic_enable(9);
    before = lock_from(64);
    say("locked from 64 on\n");
    nvic_trigger(9);
    nvic_trigger(8);
    say("unlock\n");
    unlock(before);
    return 0;
}
