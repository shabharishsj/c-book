#include <stdint.h>
#include <stdio.h>

int main(void)
{
    const uint32_t clock = 25000000;
    const uint32_t wished = 100;                /* rounds per second */

    for (uint32_t prescaler = 1; prescaler <= 256; prescaler *= 16) {
        uint32_t beats = (clock / prescaler + wished / 2) / wished;     /* rounded */
        double real = (double)clock / prescaler / beats;

        printf("prescaler %3u: count %6u%s, really %.3f per second\n", (unsigned)prescaler,
               (unsigned)beats, beats > 65536 ? " (too large)" : "", real);
    }
    return 0;
}
