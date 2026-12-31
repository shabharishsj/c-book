#include <stdbool.h>
#include <stdio.h>
#include "tiny.h"

/* Sets the bits of mask to 1 or 0, and leaves all others as they are. */
static void change_bits(uint32_t address, uint32_t mask, bool on)
{
    uint32_t value = read_register(address);

    write_register(address, on ? value | mask : value & ~mask);
}

static void set_output(uint32_t port, int pin, bool high)
{
    change_bits(CLOCK_ENABLE, port == PORT_A ? CLOCK_PORT_A : CLOCK_PORT_B, true);
    change_bits(port + OUTPUT, 1u << pin, high);
    change_bits(port + DIRECTION, 1u << pin, true);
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
