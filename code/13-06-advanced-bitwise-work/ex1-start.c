#include <stdio.h>

int main(void)
{
    unsigned int x = 0xB4;              /* 1011 0100 */

    printf("%02x\n", x & (x - 1));
    printf("%02x\n", x & (0U - x));
    printf("%02x\n", x & 0x0F);
    printf("%02x\n", x & ~0x0FU);
    return 0;
}
