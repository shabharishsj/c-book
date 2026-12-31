#include <stdint.h>
#include <stdio.h>

static uint32_t out = 0xA8;             /* pins 3, 5 and 7 are 1: leave them */

static void show(uint32_t number)
{
    const uint32_t leds = 7u;

    out = (out & ~leds) | (~number & leds);     /* active low */
}

/* What one sees: # is on. An LED is on if its pin is 0. */
static void look(void)
{
    for (int pin = 2; pin >= 0; pin--) {
        putchar(out >> pin & 1u ? '.' : '#');
    }
    printf("  others: 0x%02X\n", (unsigned)(out & ~7u));
}

int main(void)
{
    show(5);
    look();
    show(0);
    look();
    show(7);
    look();
    return 0;
}
