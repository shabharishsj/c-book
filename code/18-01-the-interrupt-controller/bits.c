#include <stdint.h>
#include <stdio.h>

/* What remains if the chip has only so many bits. */
static unsigned int stored(uint8_t written, unsigned int bits)
{
    return written & (0xFF00u >> bits) & 0xFFu;
}

int main(void)
{
    const uint8_t values[] = {1, 5, 16, 80, 200, 255};

    printf("written   8 bits   4 bits   3 bits\n");
    for (size_t i = 0; i < sizeof values; i++) {
        printf("%7u %8u %8u %8u\n", values[i], stored(values[i], 8), stored(values[i], 4),
               stored(values[i], 3));
    }
    return 0;
}
