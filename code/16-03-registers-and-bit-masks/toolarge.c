#include <stdio.h>
#include "port.h"

int main(void)
{
    uint32_t control = 0x2000;
    unsigned int clock = 72000000;
    unsigned int divider = clock / 9600;            /* 7500: too large for 12 bits */

    control = with_field(control, PORT_DIVIDER_MASK, PORT_DIVIDER_POS, divider);
    printf("wanted %u, in the register %u\n", divider,
           (unsigned)get_field(control, PORT_DIVIDER_MASK, PORT_DIVIDER_POS));
    return 0;
}
