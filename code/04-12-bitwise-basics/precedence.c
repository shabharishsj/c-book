#include <stdio.h>

int main(void)
{
    unsigned int flags = 0x06;    /* 0110: bits 1 and 2 */

    if (flags & 0x04 == 0x04) {
        printf("bit 2 is set\n");
    } else {
        printf("bit 2 is not set\n");
    }
    return 0;
}
