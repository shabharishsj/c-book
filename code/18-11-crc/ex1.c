#include <stdio.h>

int main(void)
{
    unsigned int bits = 0x28;                   /* 101000 */
    const unsigned int divisor = 0xD;           /* 1101 */

    for (int i = 2; i >= 0; i--) {
        if (bits >> (i + 3) & 1u) {
            bits ^= divisor << i;
        }
        printf("%02X\n", bits);
    }
    return 0;
}
