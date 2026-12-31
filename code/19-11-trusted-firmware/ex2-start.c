#include <stdint.h>
#include <stdio.h>

static int steps;

/* base to the power of exponent, remainder when divided by n (n below 2^32) */
static uint64_t power(uint64_t base, uint64_t exponent, uint64_t n)
{
    uint64_t result = 1;

    /* TODO */
    (void)base;
    (void)exponent;
    (void)n;
    return result;
}

int main(void)
{
    printf("%llu\n", (unsigned long long)power(3208, 2753, 3233));
    printf("%d steps\n", steps);
    steps = 0;
    printf("%llu\n", (unsigned long long)power(2, 1000000000000, 1000000007));
    printf("%d steps\n", steps);
    return 0;
}
