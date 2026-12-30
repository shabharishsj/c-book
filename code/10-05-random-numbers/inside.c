#include <stdint.h>
#include <stdio.h>

static uint32_t state = 1;

/* Hands back a number from 0 to 32767. */
static int small_rand(void)
{
    state = state * 1103515245u + 12345u;       /* the new state */
    return (int)((state >> 16) & 0x7FFFu);      /* 15 bits from its upper half */
}

int main(void)
{
    printf("first state %10u\n", (unsigned)state);
    for (int i = 0; i < 4; i++) {
        int result = small_rand();

        printf("new state   %10u -> result %5d\n", (unsigned)state, result);
    }
    return 0;
}
