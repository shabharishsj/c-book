#include <stdio.h>

int main(void)
{
    const unsigned int bcd = 0x45;

    printf("%u\n", bcd);
    printf("%x\n", bcd);
    printf("%u\n", (bcd >> 4) * 10 + (bcd & 0xF));
    printf("%x\n", bcd + 1);
    printf("%x\n", 0x49 + 1);
    return 0;
}
