#include <stdint.h>
#include <stdio.h>

static int battery_percent(uint32_t raw)
{
    /* TODO */
    (void)raw;
    return -1;
}

int main(void)
{
    const uint32_t raw[] = {0, 2048, 2100, 2327, 2606, 2607, 4095};

    for (int i = 0; i < 7; i++) {
        printf("%u: %d %%\n", (unsigned)raw[i], battery_percent(raw[i]));
    }
    return 0;
}
