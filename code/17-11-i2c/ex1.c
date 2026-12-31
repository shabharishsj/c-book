#include <stdio.h>

int main(void)
{
    const unsigned int address = 0x68;

    printf("%02X\n", address << 1);
    printf("%02X\n", address << 1 | 1);
    printf("%02X %s\n", 0xA1 >> 1, 0xA1 & 1 ? "read" : "write");
    return 0;
}
