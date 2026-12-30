#include <stdint.h>
#include <stdio.h>
#include <string.h>

struct packet {
    uint32_t from;
    uint32_t to;
    float level;
};

/* Adds up size bytes in units of 16 bits. size must be even. */
static uint32_t sum16(const void *start, size_t size)
{
    const unsigned char *bytes = start;
    uint32_t sum = 0;

    for (size_t i = 0; i + 1 < size; i += 2) {
        uint16_t unit = 0;

        memcpy(&unit, bytes + i, sizeof unit);
        sum += unit;
    }
    return sum;
}

int main(void)
{
    struct packet p = {.from = 0x00010002, .to = 0x00030004, .level = 1.0f};
    unsigned char frame[1 + sizeof p] = {1};    /* one byte, then the packet */

    memcpy(frame + 1, &p, sizeof p);
    printf("%u\n", (unsigned int)sum16(frame + 1, sizeof p));
    p.level = 2.0f;
    memcpy(frame + 1, &p, sizeof p);
    printf("%u\n", (unsigned int)sum16(frame + 1, sizeof p));
    return 0;
}
