#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { HEAD = 7, SIZE = 300 };

/* bytes 0, 1: device. 2 to 5: seconds. 6: count. Then count temperatures. */
static bool print_status(const uint8_t *bytes, size_t size)
{
    uint8_t needed = HEAD + bytes[6];

    if (size != needed) {
        return false;
    }

    uint16_t device = *(const uint16_t *)bytes;
    long seconds = bytes[2] << 24 | bytes[3] << 16 | bytes[4] << 8 | bytes[5];

    printf("device %d, up %ld s,", device, seconds);
    for (char i = 0; i < bytes[6]; i++) {
        printf(" %d", bytes[HEAD + i]);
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
