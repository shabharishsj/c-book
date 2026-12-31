#include "i2c.h"
#include "say.h"

enum { THERMOMETER = 0x48, TEMPERATURE = 0x00 };

/* In tenths of a degree. */
static bool read_temperature(int *tenths)
{
    const uint8_t number = TEMPERATURE;
    uint8_t raw[2] = {0};

    if (!i2c_write_read(THERMOMETER, &number, 1, raw, 2)) {
        return false;
    }

    int sixteenths = (int16_t)(raw[0] << 8 | raw[1]) / 16;      /* keeps the sign */

    *tenths = sixteenths * 10 / 16;
    return true;
}

int main(void)
{
    int tenths = 0;

    if (!read_temperature(&tenths)) {
        say("no answer from the thermometer\n");
        return 1;
    }
    say_number("tenths of a degree:", (uint32_t)tenths);
    return 0;
}
