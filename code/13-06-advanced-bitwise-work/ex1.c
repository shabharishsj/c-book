#include <stdio.h>

/* Turns the lowest 0 into a 1. */
static unsigned int set_lowest_zero(unsigned int x)
{
    return x | (x + 1);
}

int main(void)
{
    printf("%02x\n", set_lowest_zero(0xB4));
    printf("%02x\n", set_lowest_zero(0xB7));
    printf("%02x\n", set_lowest_zero(0));
    return 0;
}
