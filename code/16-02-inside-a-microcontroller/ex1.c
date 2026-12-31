#include <stdio.h>
#include "tiny.h"

int main(void)
{
    write_register(CLOCK_ENABLE, CLOCK_PORT_A);
    write_register(PORT_A + DIRECTION, 0xC0);
    write_register(PORT_A + OUTPUT, 0x41);
    write_register(PORT_B + DIRECTION, 0xFF);
    show_pins("first");

    write_register(CLOCK_ENABLE, CLOCK_PORT_B);
    write_register(PORT_B + DIRECTION, 0x81);
    write_register(PORT_A + OUTPUT, 0xFF);
    show_pins("second");
    return 0;
}
