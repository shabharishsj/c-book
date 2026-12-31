#include <stdio.h>
#include "hazard.h"

static void receive(void)
{
    uint32_t byte = 0;

    if ((reg_read(FLAGS) & RECEIVED) == 0) {
        return;
    }
    reg_write(FLAGS, RECEIVED);                 /* first delete, ... */
    while ((byte = reg_read(DATA)) != 0) {      /* ... then fetch everything */
        putchar((int)byte);
    }
}

static void one_more(void)
{
    device_sends_byte('!');
}

int main(void)
{
    device_sends_byte('H');
    device_sends_byte('i');
    interrupt_in_the_gap(one_more);     /* arrives during the first read */
    receive();
    printf("\nflags %u\n", (unsigned)reg_read(FLAGS));
    receive();
    printf("\nflags %u\n", (unsigned)reg_read(FLAGS));
    return 0;
}
