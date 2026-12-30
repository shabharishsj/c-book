#include <stdio.h>

int main(void)
{
    unsigned int x = 0x5A;    /* 0101 1010 */

    printf("0x%02X\n", x & 0x0FU);
    printf("0x%02X\n", x | 0x80U);
    printf("0x%02X\n", x ^ 0x0AU);
    printf("0x%02X\n", x >> 4);
    printf("0x%02X\n", (x << 4) & 0xFFU);
    return 0;
}
