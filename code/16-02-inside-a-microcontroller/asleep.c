#include <stdio.h>
#include "tiny.h"

int main(void)
{
    write_register(PORT_A + DIRECTION, 0x0F);           /* pins 0 to 3: output */
    write_register(PORT_A + OUTPUT, 0x05);
    show_pins("no clock");
    printf("direction reads as 0x%02X\n", (unsigned)read_register(PORT_A + DIRECTION));

    write_register(CLOCK_ENABLE, read_register(CLOCK_ENABLE) | CLOCK_PORT_A);
    write_register(PORT_A + DIRECTION, 0x0F);
    write_register(PORT_A + OUTPUT, 0x05);
    show_pins("with clock");
    printf("direction reads as 0x%02X\n", (unsigned)read_register(PORT_A + DIRECTION));
    return 0;
}
