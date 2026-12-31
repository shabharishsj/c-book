#include "say.h"

#define CLOCK_100HZ (*(const volatile uint32_t *)0x40028014)
#define COUNTER (*(volatile uint32_t *)0x40028018)
#define DIVIDER (*(volatile uint32_t *)0x4002801C)

int main(void)
{
    DIVIDER = 25 - 1;                           /* counts 0 to 24, so 25 beats */

    uint32_t tick = CLOCK_100HZ;

    while (CLOCK_100HZ == tick) {
        /* wait for the beginning of a tick */
    }

    uint32_t start = COUNTER;

    tick = CLOCK_100HZ;
    while (CLOCK_100HZ - tick < 10) {
        /* 10 ticks are 100 ms */
    }

    uint32_t us = COUNTER - start;

    say("100 ms measured with the counter: ");
    say(us > 99000 && us < 101000 ? "about 100000 us\n" : "something else\n");
    return 0;
}
