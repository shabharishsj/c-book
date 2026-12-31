#include <stdint.h>
#include <stdio.h>

static uint8_t cell = 0xFF;                     /* erased */

static void program(uint8_t value)
{
    cell &= value;                              /* only 1 -> 0 is possible */
    printf("wrote %02X, now there is %02X%s\n", (unsigned)value, (unsigned)cell,
           cell == value ? "" : "  <- wrong");
}

int main(void)
{
    program(0xA5);
    program(0x5A);
    cell = 0xFF;
    printf("erased\n");
    program(0x5A);
    return 0;
}
