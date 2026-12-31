#include <stdint.h>
#include <stdio.h>

static int sck;
static int mosi;
static int miso = 1;

/* The slave: reads at the rising edge, changes MISO at the falling one. */
static void slave_clock(void)
{
    static int before;
    static unsigned int in;
    static unsigned int out = 0xFF;
    static int count;

    if (!before && sck) {
        in = (in << 1 | (unsigned)mosi) & 0xFF;
        count++;
    } else if (before && !sck) {
        out = out << 1 & 0xFF;
        if (count == 8) {
            out = ~in & 0xFF;
            count = 0;
        }
        miso = out >> 7 & 1;
    }
    before = sck;
}

static uint8_t exchange(uint8_t byte)
{
    /* TODO */
    (void)byte;
    (void)mosi;
    (void)miso;
    slave_clock();
    return 0;
}

int main(void)
{
    const uint8_t bytes[] = {0x00, 0x12, 0xA5, 0xFF, 0xFF};

    for (int i = 0; i < 5; i++) {
        printf("%02X ", (unsigned)exchange(bytes[i]));
    }
    printf("\n");
    return 0;
}
