#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

bool fits_uint16(int value)
{
    return value >= 0 && value <= UINT16_MAX;
}

int main(void)
{
    printf("%d\n", fits_uint16(65535));
    printf("%d\n", fits_uint16(65536));
    printf("%d\n", fits_uint16(0));
    printf("%d\n", fits_uint16(-1));
    return 0;
}
