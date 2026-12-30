#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

bool fits_uint8(int value)
{
    return value >= 0 && value <= UINT8_MAX;
}

int main(void)
{
    int reading = 300;

    if (fits_uint8(reading)) {
        uint8_t stored = (uint8_t)reading;
        printf("stored: %d\n", stored);
    } else {
        printf("%d does not fit.\n", reading);
    }
    return 0;
}
