#include <stdio.h>

int main(void)
{
    unsigned int master = 0xF0;
    unsigned int slave = 0x0F;

    for (int beat = 0; beat < 3; beat++) {
        unsigned int out = master >> 7 & 1;

        master = (master << 1 | slave >> 7) & 0xFF;
        slave = (slave << 1 | out) & 0xFF;
    }
    printf("%02X %02X\n", master, slave);
    return 0;
}
