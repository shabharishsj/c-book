#include "reading.h"

void reading_pack(const struct reading *r, uint8_t bytes[READING_SIZE])
{
    uint16_t room = (uint16_t)r->room;

    bytes[0] = READING_VERSION;
    bytes[1] = r->sensor;
    bytes[2] = (uint8_t)(r->number >> 24);      /* the large end first */
    bytes[3] = (uint8_t)(r->number >> 16);
    bytes[4] = (uint8_t)(r->number >> 8);
    bytes[5] = (uint8_t)r->number;
    bytes[6] = (uint8_t)(room >> 8);
    bytes[7] = (uint8_t)room;
}

bool reading_unpack(struct reading *r, const uint8_t *bytes, size_t size)
{
    if (size != READING_SIZE || bytes[0] != READING_VERSION) {
        return false;
    }
    r->sensor = bytes[1];
    r->number = (uint32_t)bytes[2] << 24 | (uint32_t)bytes[3] << 16
                | (uint32_t)bytes[4] << 8 | bytes[5];
    r->room = (int16_t)(uint16_t)(bytes[6] << 8 | bytes[7]);
    return true;
}
