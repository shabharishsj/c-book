#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint8_t a = 0xFF;
    uint8_t b = 0x80;
    uint8_t c = 0x7F;

    printf("%d %d %d\n", a, b, c);
    printf("%d %d %d\n", (int8_t)a, (int8_t)b, (int8_t)c);
    return 0;
}
