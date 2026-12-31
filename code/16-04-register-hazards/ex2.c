#include <stdio.h>
#include "hazard.h"

static void change_bits(uint32_t clear, uint32_t set)
{
    interrupts_off();
    reg_write(OUT, (reg_read(OUT) & ~clear) | set);
    interrupts_on();
}

static void on_interrupt(void)
{
    reg_write(OUT, reg_read(OUT) | 0x80);
}

int main(void)
{
    reg_write(OUT, 0x0F);
    interrupt_in_the_gap(on_interrupt);
    change_bits(0x03, 0x10);
    printf("0x%02X\n", (unsigned)reg_read(OUT));
    return 0;
}
