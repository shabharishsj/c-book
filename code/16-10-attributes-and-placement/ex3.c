#include <stdint.h>
#include <stdio.h>
#include <string.h>

struct __attribute__((packed)) frame {
    uint8_t start;
    uint32_t time;
    uint16_t sum;
};

_Static_assert(sizeof(struct frame) == 7, "the frame has 7 bytes");

int main(void)
{
    const uint8_t bytes[7] = {0x7E, 0xE8, 0x03, 0, 0, 0x05, 0x02};
    struct frame f = {0};

    memcpy(&f, bytes, sizeof bytes);
    printf("start %02X, time %u, sum %u\n", (unsigned)f.start, (unsigned)f.time,
           (unsigned)f.sum);
    return 0;
}
