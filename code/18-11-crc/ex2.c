#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

static uint8_t crc8(const char *text)
{
    uint8_t crc = 0;

    for (; *text != '\0'; text++) {
        crc ^= (uint8_t)*text;
        for (int bit = 0; bit < 8; bit++) {
            crc = (uint8_t)(crc & 0x80 ? crc << 1 ^ 0x07 : crc << 1);
        }
    }
    return crc;
}

int main(void)
{
    printf("%02X\n", crc8("123456789"));
    printf("%02X\n", crc8("ab"));
    printf("%02X\n", crc8("ba"));
    return 0;
}
