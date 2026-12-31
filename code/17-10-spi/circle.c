#include <stdio.h>

static void show(const char *title, unsigned int master, unsigned int slave)
{
    printf("%-8s master %02X  slave %02X\n", title, master, slave);
}

int main(void)
{
    unsigned int master = 0xA5;
    unsigned int slave = 0x3C;

    show("before", master, slave);
    for (int beat = 1; beat <= 8; beat++) {
        unsigned int mosi = master >> 7 & 1;    /* both look at the same time */
        unsigned int miso = slave >> 7 & 1;

        master = (master << 1 | miso) & 0xFF;
        slave = (slave << 1 | mosi) & 0xFF;
        if (beat == 4 || beat == 8) {
            show(beat == 4 ? "4 beats" : "8 beats", master, slave);
        }
    }
    return 0;
}
