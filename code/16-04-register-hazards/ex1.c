#include <stdio.h>
#include "hazard.h"

static void on_interrupt(void)
{
    reg_write(SET, 8);
}

int main(void)
{
    reg_write(OUT, 1);
    reg_write(SET, 4);
    reg_write(CLEAR, 1);
    printf("%u\n", (unsigned)reg_read(OUT));

    interrupt_in_the_gap(on_interrupt);
    reg_write(OUT, reg_read(OUT) | 2);          /* OUT |= 2 */
    printf("%u\n", (unsigned)reg_read(OUT));

    interrupt_in_the_gap(on_interrupt);
    reg_write(SET, 1);
    printf("%u\n", (unsigned)reg_read(OUT));
    printf("%u\n", (unsigned)reg_read(OUT));
    return 0;
}
