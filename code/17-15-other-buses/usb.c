#include <stdint.h>
#include <stdio.h>

/* USB always sends the lower byte first. */
static unsigned int u16(const uint8_t *b)
{
    return b[0] | (unsigned)b[1] << 8;
}

int main(void)
{
    const uint8_t d[18] = {
        18, 1, 0x00, 0x02, 2, 0, 0, 64, 0x83, 0x04, 0x40, 0x57, 0x00, 0x02, 1, 2, 3, 1
    };

    if (d[0] != sizeof d || d[1] != 1) {
        printf("no device descriptor\n");
        return 1;
    }
    printf("USB %u.%u, class %u\n", u16(d + 2) >> 8, u16(d + 2) >> 4 & 15, d[4]);
    printf("maker %04X, product %04X\n", u16(d + 8), u16(d + 10));
    printf("packets of up to %u bytes\n", d[7]);
    return 0;
}
