#include <stdint.h>
#include <stdio.h>

static uint8_t state;                   /* believed: 1 is down */
static uint8_t count0 = 0xFF;           /* the lower bits of eight counters */
static uint8_t count1 = 0xFF;           /* the upper bits */

/* Returns the buttons that have just been pressed. 4 equal values are needed. */
static uint8_t update(uint8_t raw)
{
    uint8_t different = state ^ raw;

    count0 = (uint8_t)~(count0 & different);
    count1 = count0 ^ (count1 & different);
    different &= count0 & count1;               /* the counter has run over */
    state ^= different;
    return state & different;
}

int main(void)
{
    const uint8_t wire[] = {0x01, 0x81, 0x01, 0x81, 0x81, 0x81, 0x81, 0x80, 0x80};

    for (unsigned int i = 0; i < sizeof wire; i++) {
        uint8_t pressed = update(wire[i]);

        printf("%u: raw %02X, pressed %02X, state %02X\n", i, (unsigned)wire[i],
               (unsigned)pressed, (unsigned)state);
    }
    return 0;
}
