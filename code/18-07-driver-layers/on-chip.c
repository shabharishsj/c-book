#include "chip-bus.h"
#include "say.h"

#include "thermometer.h"

int main(void)
{
    const struct thermometer rooms[] = {{&chip_bus, 0x48}, {&chip_bus, 0x49}, {&chip_bus, 0x4A}};

    chip_bus_start();
    for (unsigned int i = 0; i < 3; i++) {
        int tenths = 0;

        say_number("room", i);
        if (thermometer_read(&rooms[i], &tenths)) {
            say_number("  tenths of a degree:", (uint32_t)tenths);
        } else {
            say("  no answer\n");
        }
    }
    return 0;
}
