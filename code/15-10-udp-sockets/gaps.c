#include <stdio.h>
#include "reading.h"

int main(void)
{
    /* what arrives: 3 is missing, 5 came before 4, and 6 came twice */
    const uint32_t numbers[] = {1, 2, 5, 4, 6, 6, 7};
    uint32_t newest = 0;

    for (int i = 0; i < 7; i++) {
        uint8_t bytes[READING_SIZE];
        struct reading r = {.sensor = 7, .number = numbers[i], .room = 197};

        reading_pack(&r, bytes);                /* on the way through the network */
        if (!reading_unpack(&r, bytes, sizeof bytes)) {
            continue;
        }
        if (r.number <= newest) {
            printf("%u: old, ignored\n", (unsigned)r.number);
            continue;
        }
        if (r.number > newest + 1) {
            printf("%u: %u missing before it\n", (unsigned)r.number,
                   (unsigned)(r.number - newest - 1));
        } else {
            printf("%u: ok\n", (unsigned)r.number);
        }
        newest = r.number;
    }
    return 0;
}
