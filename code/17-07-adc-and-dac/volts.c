#include <stdint.h>
#include <stdio.h>

enum { REFERENCE = 3300, STEPS = 4096 };        /* millivolts, 12 bits */

static uint32_t to_millivolts(uint32_t raw)
{
    return (raw * REFERENCE + STEPS / 2) / STEPS;
}

/* A sensor of the type TMP36: 750 mV at 25 degrees, and 10 mV per degree. */
static int to_tenths(uint32_t millivolts)
{
    return (int)millivolts - 750 + 250;         /* 1 mV is a tenth of a degree */
}

int main(void)
{
    const uint32_t raw[] = {0, 1, 931, 932, 2048, 4095};

    for (int i = 0; i < 6; i++) {
        uint32_t mv = to_millivolts(raw[i]);

        printf("%4u: %4u mV, %d tenths of a degree\n", (unsigned)raw[i], (unsigned)mv,
               to_tenths(mv));
    }
    return 0;
}
