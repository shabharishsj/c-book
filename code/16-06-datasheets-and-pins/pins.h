#ifndef PINS_H
#define PINS_H

#include <stdbool.h>
#include <stdint.h>

/* A simulated port with 8 pins. */
struct port {
    uint32_t mode;              /* 2 bits per pin: 0 input, 1 output, 2 function */
    uint32_t out;               /* 1 bit per pin */
    uint32_t open_drain;        /* 1 bit per pin: 1 only pulls down */
    uint32_t pull;              /* 2 bits per pin: 0 none, 1 up, 2 down */
};

enum { PULL_NONE = 0, PULL_UP = 1, PULL_DOWN = 2 };
enum { MODE_INPUT = 0, MODE_OUTPUT = 1, MODE_FUNCTION = 2 };

/* What presses on the wire from outside. */
enum outside { NOTHING, TO_GROUND, TO_SUPPLY };

/* reg with a new number in the 2 bits of this pin. */
uint32_t with_pin(uint32_t reg, int pin, uint32_t value);

/* What the program reads at a pin. If nobody determines it, the result is
   as random as in reality: noise decides. */
int read_pin(const struct port *p, int pin, enum outside o);

#endif
