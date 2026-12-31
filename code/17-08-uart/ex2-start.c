#include <stdint.h>
#include <stdio.h>

static uint32_t calculate(uint32_t clock, uint32_t baud, int *error)
{
    /* TODO */
    (void)clock;
    (void)baud;
    *error = 0;
    return 0;
}

int main(void)
{
    const uint32_t tests[][2] = {
        {25000000, 115200}, {8000000, 115200}, {1000000, 115200}, {11059200, 115200},
        {1000000, 3000000}
    };

    for (int i = 0; i < 5; i++) {
        int error = 0;
        uint32_t divider = calculate(tests[i][0], tests[i][1], &error);

        printf("%u: %d\n", (unsigned)divider, error);
    }
    return 0;
}
