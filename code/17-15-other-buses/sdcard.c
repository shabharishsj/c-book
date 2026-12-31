#include <stdint.h>
#include <stdio.h>

/* The checksum of the commands. More about CRC in Part 18. */
static uint8_t crc7(const uint8_t *bytes, int count)
{
    unsigned int crc = 0;

    for (int i = 0; i < count; i++) {
        for (int bit = 7; bit >= 0; bit--) {
            unsigned int top = crc >> 6 & 1;

            crc = crc << 1 & 0x7F;
            if (top != (bytes[i] >> bit & 1u)) {
                crc ^= 0x09;
            }
        }
    }
    return (uint8_t)(crc << 1 | 1);
}

static void command(uint8_t number, uint32_t argument)
{
    uint8_t c[6] = {
        (uint8_t)(0x40 | number), (uint8_t)(argument >> 24), (uint8_t)(argument >> 16),
        (uint8_t)(argument >> 8), (uint8_t)argument
    };

    c[5] = crc7(c, 5);
    printf("CMD%-2d", number);
    for (int i = 0; i < 6; i++) {
        printf(" %02X", (unsigned)c[i]);
    }
    printf("\n");
}

int main(void)
{
    command(0, 0);
    command(8, 0x1AA);
    command(17, 1234);                          /* read block 1234 */
    return 0;
}
