#include <assert.h>
#include <stdio.h>
#include "crc16.h"

static uint16_t of(const char *text)
{
    size_t size = 0;

    while (text[size] != '\0') {
        size++;
    }
    return crc16(CRC16_START, text, size);
}

int main(void)
{
    uint16_t crc = 0;
    uint8_t frame[11] = "123456789";

    assert(of("123456789") == 0x29B1);
    printf("set 19: %04X\nset 91: %04X\nset 28: %04X\n", of("set 19"), of("set 91"),
           of("set 28"));

    crc = crc16(crc16(CRC16_START, "1234", 4), "56789", 5);
    printf("in two pieces: %04X\n", crc);

    frame[9] = (uint8_t)(crc >> 8);             /* append it, upper byte first */
    frame[10] = (uint8_t)crc;
    printf("message and CRC together: %04X\n", crc16(CRC16_START, frame, sizeof frame));
    return 0;
}
