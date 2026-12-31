#include "say.h"

#define SYSTICK_CONTROL (*(volatile uint32_t *)0xE000E010)
#define SYSTICK_LOAD (*(volatile uint32_t *)0xE000E014)

enum { MOTOR = 1u << 0, LAMP = 1u << 1, TICKS = 2000 };

static volatile uint32_t port;
static volatile uint32_t wanted;                /* how the lamp should be */
static volatile uint32_t ticks;

void systick(void)                              /* called by the timer */
{
    port ^= LAMP;
    wanted ^= LAMP;
    ticks++;
}

int main(void)
{
    uint32_t lost = 0;

    SYSTICK_LOAD = 10007 - 1;                   /* every 10,007 clock cycles */
    SYSTICK_CONTROL = 7;                        /* on, with interrupt */
    while (ticks < TICKS) {
        port ^= MOTOR;                          /* read, change, write back */

        __asm__ volatile ("cpsid i");           /* no interrupts: check in peace */
        if (((port ^ wanted) & LAMP) != 0) {
            lost++;
            wanted ^= LAMP;
        }
        __asm__ volatile ("cpsie i");
    }
    SYSTICK_CONTROL = 0;
    say_number("lost:", lost);
    return 0;
}
