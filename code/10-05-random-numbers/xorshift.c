#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

/* The state must never be 0. */
static uint32_t next_random(uint32_t *state)
{
    uint32_t x = *state;

    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

int main(void)
{
    uint32_t state = 1;

    for (int i = 0; i < 4; i++) {
        printf("%" PRIu32 "\n", next_random(&state));
    }
    return 0;
}
