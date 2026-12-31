#include <stdio.h>
#include "hazard.h"

static void receive(void)
{
    /* TODO */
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
