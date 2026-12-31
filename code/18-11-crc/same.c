#include <stdio.h>
#include "crc16.h"

uint16_t crc16_bits(uint16_t crc, const void *data, size_t size);
uint16_t crc16_table(uint16_t crc, const void *data, size_t size);

int main(void)
{
    static uint8_t data[1000];
    uint32_t random = 1;
    int different = 0;

    for (size_t i = 0; i < sizeof data; i++) {
        random = random * 1103515245 + 12345;
        data[i] = (uint8_t)(random >> 16);
    }
    for (size_t size = 0; size < sizeof data; size++) {
        uint16_t crc = crc16(CRC16_START, data, size);

        different += crc != crc16_bits(CRC16_START, data, size);
        different += crc != crc16_table(CRC16_START, data, size);
    }
    printf("%d are different\n", different);
    return 0;
}
