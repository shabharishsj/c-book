#include <stdint.h>
#include <stdio.h>

int main(void)
{
    int32_t temperature = -5;
    uint8_t status = 0b1100'1000;
    uint64_t bytes = 5'000'000'000;

    printf("%w32d\n", temperature);
    printf("%w64u\n", bytes);
    printf("%b %#b %08b\n", status, status, 5);
    printf("%w8x\n", status);
    return 0;
}
