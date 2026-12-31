#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint8_t cell = 0xFF;
    const uint8_t values[] = {0xF0, 0x3C, 0x31};

    for (int i = 0; i < 3; i++) {
        cell &= values[i];
        printf("%02X\n", (unsigned)cell);
    }
    return 0;
}
