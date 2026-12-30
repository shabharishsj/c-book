#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint8_t a = 0xCA;    /* 1100 1010 */
    uint8_t b = 0x0F;    /* 0000 1111 */

    printf("0x%02X\n", a & b);
    printf("0x%02X\n", a | b);
    printf("0x%02X\n", a ^ b);
    printf("0x%02X\n", (uint8_t)~a);
    return 0;
}
