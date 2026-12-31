#include <stdint.h>

#define LEDS (*(uint32_t *)0x40028000)          /* volatile is missing */

void flash(void)
{
    LEDS = 1;
    for (int i = 0; i < 1000000; i++) {
        /* wait a little */
    }
    LEDS = 0;
}
