#include <ctype.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { HEAD = 7, SIZE = 300 };

/* bytes 0, 1: device. 2 to 5: seconds. 6: count. Then count temperatures. */
static bool print_status(const uint8_t *bytes, size_t size)
{
    if (size < HEAD || size != (size_t)HEAD + bytes[6]) {
        return false;
    }

    unsigned int device = (unsigned int)bytes[0] << 8 | bytes[1];
    uint32_t seconds = (uint32_t)bytes[2] << 24 | (uint32_t)bytes[3] << 16
                       | (uint32_t)bytes[4] << 8 | bytes[5];

    printf("device %u, up %" PRIu32 " s,", device, seconds);
    for (size_t i = HEAD; i < size; i++) {
        int value = bytes[i];

        printf(" %d", value < 128 ? value : value - 256);
    }
    printf("\n");
    return true;
}

/* Reads pairs of hex digits. Returns their number, or 0 if something is wrong. */
static size_t read_hex(const char *text, uint8_t *bytes, size_t room)
{
    size_t size = 0;
    unsigned int value = 0;

    for (; isxdigit((unsigned char)text[0]) && isxdigit((unsigned char)text[1]); text += 2) {
        if (size == room || sscanf(text, "%2x", &value) != 1) {
            return 0;
        }
        bytes[size] = (uint8_t)value;
        size++;
    }
    return *text == '\0' ? size : 0;
}

int main(void)
{
    static char line[2 * SIZE + 2];
    static uint8_t bytes[SIZE];

    while (fgets(line, sizeof line, stdin) != NULL) {
        line[strcspn(line, "\n")] = '\0';

        size_t size = read_hex(line, bytes, sizeof bytes);

        if (!print_status(bytes, size)) {
            printf("refused\n");
        }
    }
    return 0;
}
