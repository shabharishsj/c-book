#include <stdio.h>

int main(void)
{
    unsigned _BitInt(12) a = 3000;
    unsigned _BitInt(12) b = 3000;
    unsigned _BitInt(12) average = (a + b) / 2;

    /* BROKEN - do not copy */
    printf("%u\n", (unsigned int)average);
    return 0;
}
