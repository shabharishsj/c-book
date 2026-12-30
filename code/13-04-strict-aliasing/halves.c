#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* Copies the bytes. */
uint32_t with_memcpy(uint32_t x)
{
    uint16_t half[2] = {0};
    uint32_t result = 0;

    memcpy(half, &x, sizeof half);

    uint16_t first = half[0];

    half[0] = half[1];
    half[1] = first;
    memcpy(&result, half, sizeof result);
    return result;
}

/* Calculates with the value. This one is best. */
uint32_t with_shifts(uint32_t x)
{
    return x << 16 | x >> 16;
}

int main(void)
{
    printf("%08x\n", (unsigned int)with_memcpy(0x11112222));
    printf("%08x\n", (unsigned int)with_shifts(0x11112222));
    return 0;
}
