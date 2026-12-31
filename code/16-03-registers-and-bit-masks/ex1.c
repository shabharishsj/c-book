#include <stdio.h>
#include "port.h"

int main(void)
{
    uint32_t c = 0x0EA6206B;

    printf("%d %d %d\n", (c & PORT_ON) != 0, (c & PORT_SEND) != 0, (c & PORT_RECEIVE) != 0);
    printf("%u\n", (unsigned)get_field(c, PORT_PARITY_MASK, PORT_PARITY_POS));
    printf("%d\n", (c & PORT_STOP_TWO) != 0);
    printf("%u\n", (unsigned)get_field(c, PORT_DIVIDER_MASK, PORT_DIVIDER_POS));
    return 0;
}
