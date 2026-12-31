#include <stdint.h>
#include <stdio.h>

enum { BITS = 16 };

int main(void)
{
    const int16_t left = 0x1234;
    const int16_t right = -2;
    const uint16_t words[2] = {(uint16_t)left, (uint16_t)right};
    char ws[2 * BITS + 1] = "";
    char sd[2 * BITS + 1] = "";

    for (int i = 0; i < 2 * BITS; i++) {
        int bit = BITS - 1 - i % BITS;                  /* the highest one first */

        sd[i] = words[i / BITS] >> bit & 1 ? '1' : '0';
        ws[i] = (i + 1) / BITS % 2 ? '1' : '0';         /* one beat earlier */
    }
    printf("WS %s\nSD %s\n", ws, sd);
    printf("bit clock for 48 kHz: %d Hz\n", 48000 * 2 * BITS);
    return 0;
}
