#include <stdbool.h>
#include "crc16.h"

static uint16_t table[256];
static bool ready;

/* What eight rounds make of each upper byte. */
static void prepare(void)
{
    for (unsigned int i = 0; i < 256; i++) {
        uint16_t crc = (uint16_t)(i << 8);

        for (int bit = 0; bit < 8; bit++) {
            crc = (uint16_t)(crc & 0x8000 ? crc << 1 ^ 0x1021 : crc << 1);
        }
        table[i] = crc;
    }
    ready = true;
}

uint16_t crc16(uint16_t crc, const void *data, size_t size)
{
    const uint8_t *bytes = data;

    if (!ready) {
        prepare();
    }
    for (size_t i = 0; i < size; i++) {
        crc = (uint16_t)(crc << 8 ^ table[crc >> 8 ^ bytes[i]]);
    }
    return crc;
}
