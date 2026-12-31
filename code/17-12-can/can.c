#include "can.h"

enum { SPEED_ID = 0x0B4, SPEED_LENGTH = 8 };

struct can_frame speed_pack(const struct speed *s)
{
    struct can_frame f = {.id = SPEED_ID, .length = SPEED_LENGTH};

    f.data[0] = (uint8_t)(s->centi_kmh >> 8);
    f.data[1] = (uint8_t)s->centi_kmh;
    f.data[2] = s->brake;
    f.data[7] = s->counter & 0x0F;
    return f;
}

bool speed_unpack(const struct can_frame *f, struct speed *s)
{
    if (f->id != SPEED_ID || f->length < SPEED_LENGTH) {
        return false;
    }
    s->centi_kmh = (unsigned int)f->data[0] << 8 | f->data[1];
    s->brake = (f->data[2] & 1) != 0;
    s->counter = f->data[7] & 0x0F;
    return true;
}
