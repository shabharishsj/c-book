#include "board.h"

/* Counts up by itself, 100 times per second. Only for reading. */
#define CLOCK_100HZ (*(const volatile uint32_t *)0x40028014)

void wait_ms(int ms)
{
    uint32_t start = CLOCK_100HZ;

    while (CLOCK_100HZ - start < (uint32_t)ms / 10) {
        /* look again, until enough time has passed */
    }
}
