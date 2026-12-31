#include <stdint.h>

#include "say.h"

#define TICK_CONTROL (*(volatile uint32_t *)0xE000E010)
#define TICK_RELOAD  (*(volatile uint32_t *)0xE000E014)
#define TICK_NOW     (*(volatile uint32_t *)0xE000E018)

#define TICK_MASK 0x00FFFFFFu           /* it has 24 bits */

static volatile uint32_t input = 100;
static volatile uint32_t output;

/* 1 + 2 + 3 + ... + input */
static uint32_t with_loop(void)
{
    uint32_t sum = 0;

    for (uint32_t i = 1; i <= input; i++) {
        sum += i;
    }
    return sum;
}

static uint32_t with_formula(void)
{
    uint32_t n = input;

    return n * (n + 1) / 2;
}

/* How many ticks does it take? At most 16 million. (The mask makes the
   subtraction right, also if the timer began again at the top in between.) */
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

    say_number("loop", cycles_of(with_loop) - empty);
    say_number("formula", cycles_of(with_formula) - empty);
}
