#include "say.h"

#define TIMER0_CONTROL (*(volatile uint32_t *)0x40000000)
#define TIMER0_VALUE   (*(volatile uint32_t *)0x40000004)
#define TIMER0_RELOAD  (*(volatile uint32_t *)0x40000008)

static void stopwatch_start(void)
{
    TIMER0_RELOAD = 0xFFFFFFFF;                 /* as far as possible */
    TIMER0_VALUE = 0xFFFFFFFF;
    TIMER0_CONTROL = 1;                         /* on, no interrupt */
}

static uint32_t now(void)
{
    return 0u - TIMER0_VALUE;                   /* it counts down: turn it round */
}

static uint32_t sum(uint32_t n)
{
    volatile uint32_t total = 0;

    for (uint32_t i = 0; i < n; i++) {
        total += i;
    }
    return total;
}

int main(void)
{
    uint32_t start = 0;
    uint32_t small = 0;
    uint32_t large = 0;

    stopwatch_start();
    start = now();
    sum(100);
    small = now() - start;
    start = now();
    sum(1000);
    large = now() - start;
    say(large > 9 * small && large < 11 * small ? "ten times the work, ten times the time\n"
                                                : "strange\n");
    return 0;
}
