#include <stdio.h>

int main(void)
{
    int temperature = -5;
    unsigned int same_bits = (unsigned int)temperature;

    printf("%u\n", same_bits);
    printf("%d\n", -1 < 1);
    printf("%d\n", -1 < 1U);
    return 0;
}
