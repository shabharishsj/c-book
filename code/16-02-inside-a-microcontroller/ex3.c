#include <stdio.h>
#include "tiny.h"

int main(void)
{
    write_register(CLOCK_ENABLE, read_register(CLOCK_ENABLE) | 1u << 3);
    write_register(PORT_B + DIRECTION, 0xFF);
    write_register(PORT_B + OUTPUT, 0xAA);
    show_pins("pattern");
    return 0;
}
