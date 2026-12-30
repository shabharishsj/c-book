#include <stdint.h>
#include <stdio.h>
#include <string.h>

_Static_assert(sizeof(double) == sizeof(uint64_t), "double must have 64 bits");

/* Only for positive numbers that are not infinite. */
static double next_larger(double d)
{
    uint64_t bits = 0;

    memcpy(&bits, &d, sizeof bits);
    bits++;
    memcpy(&d, &bits, sizeof d);
    return d;
}

int main(void)
{
    printf("%.20g\n", next_larger(1.0));
    printf("%.20g\n", next_larger(1000000.0));
    printf("%.20g\n", next_larger(9007199254740992.0));
    return 0;
}
