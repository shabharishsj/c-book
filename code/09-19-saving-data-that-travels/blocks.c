#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "bytes.h"

/* Returns false if a block claims more than there is. */
static bool read_blocks(const uint8_t *in, size_t size)
{
    size_t place = 0;

    while (size - place >= 3) {
        uint8_t kind = in[place];
        uint16_t length = get_u16(in + place + 1);
        const uint8_t *content = in + place + 3;

        if (length > size - place - 3) {
            return false;
        }
        if (kind == 'T' && length == 2) {
            printf("temperature %d\n", (int16_t)get_u16(content));
        } else if (kind == 'N') {
            printf("name %.*s\n", (int)length, (const char *)content);
        } else {
            printf("unknown block '%c', skipped %d bytes\n", kind, length);
        }
        place += 3 + (size_t)length;
    }
    return place == size;
}

int main(void)
{
    const uint8_t data[] = {
        'T', 2, 0, 0xC9, 0x00,
        'H', 1, 0, 45,                      /* from a newer version */
        'N', 5, 0, 'c', 'e', 'l', 'l', 'a'
    };

    printf("%s\n", read_blocks(data, sizeof data) ? "ok" : "damaged");
    return 0;
}
