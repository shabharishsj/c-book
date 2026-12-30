#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint8_t a = 0x40;
    uint8_t b = 0xC0;
    uint8_t c = 0xF0;

    printf("%d %d %d\n", a, b, c);
    printf("%d %d %d\n", (int8_t)a, (int8_t)b, (int8_t)c);
    return 0;
}
