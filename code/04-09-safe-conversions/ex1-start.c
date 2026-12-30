#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

bool fits_int8(int value)
{
    return value >= INT8_MIN && value <= INT8_MAX;
}

int main(void)
{
    printf("%d\n", fits_int8(127));
    printf("%d\n", fits_int8(128));
    printf("%d\n", fits_int8(-128));
    printf("%d\n", fits_int8(-129));
    return 0;
}
