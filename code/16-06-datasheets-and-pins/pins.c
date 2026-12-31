#include "pins.h"

uint32_t with_pin(uint32_t reg, int pin, uint32_t value)
{
    return (reg & ~(3u << (pin * 2))) | (value & 3u) << (pin * 2);
}

/* A small generator: the ghost in the wire. */
static int noise(void)
{
    static uint32_t state = 12345;

    state = state * 1103515245u + 12345u;
    return state >> 16 & 1;
}

int read_pin(const struct port *p, int pin, enum outside o)
{
    if ((p->mode >> (pin * 2) & 3u) == MODE_OUTPUT) {
        bool high = p->out >> pin & 1u;

        if (!high) {
            return 0;
        }
        if ((p->open_drain >> pin & 1u) == 0) {
            return 1;
        }
    }
    if (o != NOTHING) {
        return o == TO_SUPPLY;
    }
    switch (p->pull >> (pin * 2) & 3u) {
    case PULL_UP:
        return 1;
    case PULL_DOWN:
        return 0;
    default:
        return noise();
    }
}
