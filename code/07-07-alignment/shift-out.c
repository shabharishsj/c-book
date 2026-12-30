#include <stdint.h>
#include <stdio.h>

uint32_t read_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8
           | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

int main(void)
{
    const uint8_t packet[5] = {7, 0x10, 0x27, 0, 0};

    printf("%u\n", (unsigned int)read_u32(packet + 1));
    return 0;
}
