#include <string.h>
#include "fake.h"
#include "reg.h"

enum { PINS = 16 };

struct gpio fake_port;
volatile uint32_t fake_clock;

static enum outside connected[PINS];
static uint32_t was_high;
static uint32_t was_low;

void fake_reset(void)
{
    memset(&fake_port, 0, sizeof fake_port);
    memset(connected, 0, sizeof connected);
    fake_port.mode = 0xFFFFFFFF;                /* all pins analog: saves current */
    fake_clock = 0;
    was_high = 0;
    was_low = 0;
}

void fake_connect(unsigned int pin, enum outside what)
{
    connected[pin] = what;
}

char fake_level(unsigned int pin)
{
    uint32_t mode = fake_port.mode >> (2 * pin) & 3u;
    uint32_t pull = fake_port.pull >> (2 * pin) & 3u;

    if (mode == 1) {
        return fake_port.out >> pin & 1u ? 'H' : 'L';
    }
    if (connected[pin] != OPEN) {
        return connected[pin] == HIGH ? 'H' : 'L';
    }
    return pull == PULL_UP ? 'H' : pull == PULL_DOWN ? 'L' : '?';
}

bool fake_was(unsigned int pin, char level)
{
    return ((level == 'H' ? was_high : was_low) >> pin & 1u) != 0;
}

/* Notes which levels the outputs have shown so far. */
static void look_at_outputs(void)
{
    for (unsigned int pin = 0; pin < PINS; pin++) {
        if ((fake_port.mode >> (2 * pin) & 3u) == 1) {
            if (fake_level(pin) == 'H') {
                was_high |= 1u << pin;
            } else {
                was_low |= 1u << pin;
            }
        }
    }
}

void reg_write(volatile uint32_t *reg, uint32_t value)
{
    if (reg == &fake_clock) {
        *reg = value;
    } else if ((fake_clock & 1u) == 0 || reg == &fake_port.in) {
        return;                                 /* no clock, or read only */
    } else if (reg == &fake_port.set) {
        fake_port.out |= value;
    } else if (reg == &fake_port.clear) {
        fake_port.out &= ~value;
    } else {
        *reg = value;
    }
    look_at_outputs();
}

uint32_t reg_read(volatile uint32_t *reg)
{
    if (reg != &fake_clock && (fake_clock & 1u) == 0) {
        return 0;
    }
    if (reg == &fake_port.in) {
        uint32_t in = 0;

        for (unsigned int pin = 0; pin < PINS; pin++) {
            in |= (uint32_t)(fake_level(pin) == 'H') << pin;
        }
        return in;
    }
    return *reg;
}
