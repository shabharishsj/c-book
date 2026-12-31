#include <stdint.h>
#include <stdio.h>

enum { REFERENCE = 3300, STEPS = 4096, EMPTY = 3300, FULL = 4200 };

static int battery_percent(uint32_t raw)
{
    int mv = (int)(raw * REFERENCE * 2 / STEPS);

    if (mv <= EMPTY) {
        return 0;
    }
    if (mv >= FULL) {
        return 100;
    }
    return (mv - EMPTY) * 100 / (FULL - EMPTY);
}

int main(void)
{
    const uint32_t raw[] = {0, 2048, 2100, 2327, 2606, 2607, 4095};

    for (int i = 0; i < 7; i++) {
        printf("%u: %d %%\n", (unsigned)raw[i], battery_percent(raw[i]));
    }
    return 0;
}
