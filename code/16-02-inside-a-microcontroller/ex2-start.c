#include <stdbool.h>
#include <stdio.h>
#include "tiny.h"

static void set_output(uint32_t port, int pin, bool high)
{
    /* TODO: clock, output, direction */
    (void)port;
    (void)pin;
    (void)high;
}

int main(void)
{
    set_output(PORT_A, 3, true);
    show_pins("A3 high");
    set_output(PORT_B, 7, false);
    show_pins("B7 low");
    set_output(PORT_A, 0, true);
    show_pins("A0 high");
    set_output(PORT_A, 3, false);
    show_pins("A3 low");
    return 0;
}
