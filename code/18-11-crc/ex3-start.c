#include <stdint.h>
#include <stdio.h>

static uint8_t table[256];

static void prepare(void)
{
    for (unsigned int i = 0; i < 256; i++) {
        uint8_t crc = (uint8_t)i;

        for (int bit = 0; bit < 7; bit++) {
            crc = (uint8_t)(crc & 0x80 ? crc << 1 ^ 0x07 : crc << 1);
        }
        table[i] = crc;
    }
}

static uint8_t crc8(const char *text)
{
    uint8_t crc = 0;

    for (; *text != '\0'; text++) {
        crc = table[crc] ^ (uint8_t)*text;
    }
    return crc;
}

int main(void)
{
    prepare();
    printf("%02X\n", crc8("123456789"));
    return 0;
}
