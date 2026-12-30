#include <stdint.h>
#include <stdio.h>

/* a must be a power of two. */
uintptr_t round_up(uintptr_t n, uintptr_t a)
{
    return (n + a - 1) & ~(a - 1);
}

int main(void)
{
    for (uintptr_t n = 14; n <= 18; n++) {
        printf("%ju -> %ju\n", (uintmax_t)n, (uintmax_t)round_up(n, 16));
    }
    return 0;
}
