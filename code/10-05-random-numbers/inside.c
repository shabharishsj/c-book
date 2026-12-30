#include <stdint.h>
#include <stdio.h>

static uint32_t state = 1;

/* Hands back a number from 0 to 32767. */
static int small_rand(void)
{
    state = state * 1103515245u + 12345u;
    return (int)((state >> 16) & 0x7FFFu);
}

int main(void)
{
    for (int i = 0; i < 4; i++) {
        uint32_t before = state;
        int result = small_rand();

        printf("state %10u -> result %5d\n", (unsigned)before, result);
    }
    return 0;
}
