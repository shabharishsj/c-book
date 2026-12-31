#include "thermometer.h"

enum { REGISTER_TEMPERATURE = 0 };

bool thermometer_read(const struct thermometer *t, int *tenths)
{
    const uint8_t number = REGISTER_TEMPERATURE;
    uint8_t raw[2] = {0};
    int sixteenths = 0;

    if (!t->bus->exchange(t->bus->context, t->address, &number, 1, raw, sizeof raw)) {
        return false;
    }
    sixteenths = (int16_t)(raw[0] << 8 | raw[1]) / 16;  /* the upper 12 bits */
    *tenths = sixteenths * 10 / 16;
    return true;
}
