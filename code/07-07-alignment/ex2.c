#include <stdint.h>
#include <stdio.h>

uint16_t read_u16(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}

uint32_t read_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8
           | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

int main(void)
{
    const uint8_t message[7] = {3, 0x02, 0x01, 0x40, 0x42, 0x0F, 0x00};

    printf("type %u, length %u, serial %u\n", (unsigned int)message[0],
           (unsigned int)read_u16(message + 1), (unsigned int)read_u32(message + 3));
    return 0;
}
