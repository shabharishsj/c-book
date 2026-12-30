#include <stdio.h>

int main(void)
{
    unsigned int x = 0x5A;    /* 0101 1010 */

    printf("0x%02X\n", x & 0xF0U);
    printf("0x%02X\n", x | 0x01U);
    printf("0x%02X\n", x ^ 0xFFU);
    printf("0x%02X\n", x >> 4);
    printf("0x%02X\n", (x << 4) & 0xFFU);
    return 0;
}
