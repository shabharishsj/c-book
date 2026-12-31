#include <stdio.h>
#include "tiny.h"

int main(void)
{
    write_register(CLOCK_ENABLE, 3);            /* port B is bit 3 */
    write_register(PORT_B + DIRECTION, 0xFF);
    write_register(PORT_B + 1, 0xAA);           /* the second register */
    show_pins("pattern");
    return 0;
}
