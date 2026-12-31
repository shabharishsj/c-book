#include <stdio.h>
#include "capture.h"

int main(void)
{
    /* The timer counts microseconds with 16 bits. The wheel: every 25,000. */
    const uint32_t edges[] = {10000, 35000, 60000, 85000, 110000};
    struct capture c = {0};

    for (unsigned int i = 0; i < sizeof edges / sizeof edges[0]; i++) {
        uint16_t captured = (uint16_t)edges[i];         /* so much is left of it */
        uint32_t f = 0;

        capture_edge(&c, captured);
        f = capture_frequency(&c, 1000000);
        printf("captured %5u, period %5u, %u.%u Hz\n", (unsigned)captured,
               (unsigned)c.period, (unsigned)(f / 10), (unsigned)(f % 10));
    }
    return 0;
}
