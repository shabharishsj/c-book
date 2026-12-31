#include <stdint.h>
#include <stdio.h>

static uint32_t read_u32(const uint8_t *bytes)
{
    uint32_t value = 0;

    for (int i = 0; i < 4; i++) {
        value |= (uint32_t)bytes[i] << (8 * i);
    }
    return value;
}

static void write_u32(uint8_t *bytes, uint32_t value)
{
    for (int i = 0; i < 4; i++) {
        bytes[i] = (uint8_t)(value >> (8 * i));
    }
}

int main(void)
{
    uint8_t frame[9] = {0x7E, 0xE8, 0x03, 0, 0, 0xD0, 0x07, 0, 0x80};

    printf("%u\n", (unsigned)read_u32(frame + 1));
    printf("0x%08X\n", (unsigned)read_u32(frame + 5));
    write_u32(frame + 1, 0x12345678);
    for (int i = 0; i < 9; i++) {
        printf("%02X ", (unsigned)frame[i]);
    }
    printf("\n");
    return 0;
}
