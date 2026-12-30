#include <limits.h>
#include <stdio.h>

int main(void)
{
    unsigned int zero = 0;
    unsigned char small = 250;

    small += 10;
    printf("%d\n", small);
    printf("%d\n", zero - 1 == UINT_MAX);
    printf("%d\n", -7 / 2);
    printf("%u\n", 1U << 31);
    return 0;
}
