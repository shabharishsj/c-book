#include <stdint.h>
#include <stdio.h>

static uint32_t set_mode(uint32_t reg, unsigned int pin, uint32_t mode)
{
    return reg | mode << pin;
}

int main(void)
{
    uint32_t reg = 0xC000000F;              /* pins 0, 1 and 15: 11 */

    reg = set_mode(reg, 5, 1);
    printf("0x%08X\n", (unsigned)reg);
    reg = set_mode(reg, 0, 2);
    printf("0x%08X\n", (unsigned)reg);
    reg = set_mode(reg, 15, 0);
    printf("0x%08X\n", (unsigned)reg);
    return 0;
}
