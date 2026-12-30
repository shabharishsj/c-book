#include <stdio.h>

int main(void)
{
    unsigned int lamps = 0x03;

    lamps = 1U << 3;
    printf("0x%02X\n", lamps);
    return 0;
}
