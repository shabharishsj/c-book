#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

struct sample {
    int scl;
    int sda;
};

static bool clock_stays_high(struct sample before, struct sample now)
{
    return before.scl == 1 && now.scl == 1;
}

static bool is_start(struct sample before, struct sample now)
{
    return clock_stays_high(before, now) && before.sda == 1 && now.sda == 0;
}

static bool is_stop(struct sample before, struct sample now)
{
    return clock_stays_high(before, now) && before.sda == 0 && now.sda == 1;
}

int main(void)
{
    const struct sample wire[] = {
        {1, 1}, {1, 0}, {0, 0}, {0, 1}, {1, 1}, {0, 1}, {0, 0}, {1, 0}, {0, 0}, {1, 0},
        {1, 1}, {1, 1}, {1, 0}, {0, 0}, {0, 1}, {0, 0}, {1, 0}, {1, 1}
    };
    int starts = 0;
    int stops = 0;

    for (size_t i = 1; i < sizeof wire / sizeof wire[0]; i++) {
        starts += is_start(wire[i - 1], wire[i]);
        stops += is_stop(wire[i - 1], wire[i]);
    }
    printf("%d starts, %d stops\n", starts, stops);
    return 0;
}
