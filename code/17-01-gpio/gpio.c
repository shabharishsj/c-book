#include <assert.h>
#include "gpio.h"
#include "reg.h"

enum { PINS = 16, MODE_INPUT = 0, MODE_OUTPUT = 1 };

/* Puts a number into the 2 bits of this pin, and leaves the others alone. */
static void write_field(volatile uint32_t *reg, unsigned int pin, uint32_t value)
{
    uint32_t old = reg_read(reg);

    old &= ~(3u << (2 * pin));
    reg_write(reg, old | value << (2 * pin));
}

void gpio_write(struct gpio *port, unsigned int pin, bool level)
{
    assert(pin < PINS);
    reg_write(level ? &port->set : &port->clear, 1u << pin);
}

bool gpio_read(struct gpio *port, unsigned int pin)
{
    assert(pin < PINS);
    return (reg_read(&port->in) >> pin & 1u) != 0;
}

void gpio_output(struct gpio *port, unsigned int pin, bool level)
{
    gpio_write(port, pin, level);               /* first the level ... */
    write_field(&port->mode, pin, MODE_OUTPUT); /* ... then let it out */
}

void gpio_input(struct gpio *port, unsigned int pin, enum gpio_pull pull)
{
    assert(pin < PINS);
    write_field(&port->pull, pin, pull);
    write_field(&port->mode, pin, MODE_INPUT);
}
