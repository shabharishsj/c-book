#include <stdint.h>
#include <stdio.h>

uint16_t read_u16(const uint8_t *p)
{
    return 0;
}

uint32_t read_u32(const uint8_t *p)
{
    return 0;
}

int main(void)
{
    const uint8_t message[7] = {3, 0x02, 0x01, 0x40, 0x42, 0x0F, 0x00};

    printf("type %u, length %u, serial %u\n", (unsigned int)message[0], 0U, 0U);
    return 0;
}
