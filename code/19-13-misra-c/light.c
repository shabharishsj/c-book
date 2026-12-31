#include <stdint.h>

#define LEDS_ADDRESS 0x40028000UL

void light_on(void);

void light_on(void)
{
    /* Deviation D1: the address of a register is a number from the manual of the
       chip. There is no way to reach it without this cast. */
    /* cppcheck-suppress misra-c2012-11.4 */
    volatile uint32_t *leds = (volatile uint32_t *)LEDS_ADDRESS;

    *leds = 1U;
}
