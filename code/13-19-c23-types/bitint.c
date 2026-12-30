#include <limits.h>
#include <stdio.h>

int main(void)
{
    unsigned _BitInt(12) reading = 4095;
    unsigned _BitInt(4) a = 15;
    unsigned _BitInt(4) b = 1;
    unsigned char c = 255;
    unsigned char d = 1;

    reading++;
    printf("%u\n", (unsigned int)reading);
    printf("%u\n", (unsigned int)(a + b));
    printf("%d\n", c + d);
    printf("%zu %zu\n", sizeof reading, sizeof(_BitInt(256)));
    printf("%d\n", BITINT_MAXWIDTH);
    return 0;
}
