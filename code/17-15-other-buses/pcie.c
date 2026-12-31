#include <stdint.h>
#include <stdio.h>

int main(void)
{
    const uint8_t space[8] = {0x86, 0x80, 0x3E, 0x15, 0x06, 0x04, 0x10, 0x00};
    const uint32_t read_back = 0xFFFE0000;      /* after writing FFFFFFFF */

    printf("maker %02X%02X, device %02X%02X\n", (unsigned)space[1], (unsigned)space[0],
           (unsigned)space[3], (unsigned)space[2]);
    printf("wants %u KB\n", (unsigned)((~(read_back & 0xFFFFFFF0u) + 1) / 1024));
    return 0;
}
