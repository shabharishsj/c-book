#include <stdint.h>
#include <stdio.h>

static uint16_t pack(uint8_t red, uint8_t green, uint8_t blue)
{
    return (uint16_t)(red >> 3 << 11 | green >> 2 << 5 | blue >> 3);
}

static uint8_t unpack_green(uint16_t colour)
{
    unsigned int g = colour >> 5 & 0x3FU;

    return (uint8_t)(g << 2 | g >> 4);
}

int main(void)
{
    printf("%04x\n", (unsigned int)pack(255, 0, 0));
    printf("%04x\n", (unsigned int)pack(0, 255, 0));
    printf("%04x\n", (unsigned int)pack(255, 165, 0));
    printf("%d %d %d\n", unpack_green(0x07E0), unpack_green(0xFD20), unpack_green(0));
    return 0;
}
