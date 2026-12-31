#include <stdint.h>

#include "say.h"

#define TICK_CONTROL (*(volatile uint32_t *)0xE000E010)
#define TICK_RELOAD  (*(volatile uint32_t *)0xE000E014)
#define TICK_NOW     (*(volatile uint32_t *)0xE000E018)

#define TICK_MASK 0x00FFFFFFu           /* it has 24 bits */

static volatile uint32_t input = 1000;
static volatile uint32_t output;

static uint32_t with_division(void)
{
    uint32_t sum = 0;

    for (uint32_t i = 0; i < 100; i++) {
        sum += input / 10u;
    }
    return sum;
}

static uint32_t with_shift(void)
{
    uint32_t sum = 0;

    for (uint32_t i = 0; i < 100; i++) {
        sum += input >> 3;
    }
    return sum;
}

/* How many cycles does it take? At most 16 million. */
static uint32_t cycles_of(uint32_t (*function)(void))
{
    uint32_t start = TICK_NOW;

    output = function();
    return (start - TICK_NOW) & TICK_MASK;      /* it counts down */
}

static uint32_t nothing(void)
{
    return 0;
}

int main(void)
{
    TICK_RELOAD = TICK_MASK;
    TICK_CONTROL = 5;                           /* on, clock of the processor */

    uint32_t empty = cycles_of(nothing);        /* the measuring costs something, too */

    say_number("division", cycles_of(with_division) - empty);
    say_number("shift", cycles_of(with_shift) - empty);
}
