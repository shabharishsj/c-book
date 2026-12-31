#include <stdint.h>
#include <stdio.h>

static int to_tenths(uint8_t high, uint8_t low)
{
    /* TODO */
    (void)high;
    (void)low;
    return 0;
}

int main(void)
{
    printf("%d\n", to_tenths(0x15, 0x80));
    printf("%d\n", to_tenths(0x00, 0x00));
    printf("%d\n", to_tenths(0xFF, 0x80));
    printf("%d\n", to_tenths(0xE7, 0x00));
    printf("%d\n", to_tenths(0x7F, 0xF0));
    return 0;
}
