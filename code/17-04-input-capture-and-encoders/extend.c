#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* The handler sees a captured value. overflow_waiting: the overflow flag is
   also set, and has not been counted yet. */
static uint32_t full_time(uint32_t overflows, uint16_t captured, bool overflow_waiting)
{
    if (overflow_waiting && captured < 0x8000) {
        overflows++;                    /* small number: the edge came after it */
    }
    return overflows << 16 | captured;
}

int main(void)
{
    printf("%u\n", (unsigned)full_time(1, 65530, true));    /* before the overflow */
    printf("%u\n", (unsigned)full_time(1, 5, true));        /* after it */
    printf("%u\n", (unsigned)full_time(2, 5, false));       /* already counted */
    return 0;
}
