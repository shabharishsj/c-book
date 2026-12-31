#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "crc16.h"

enum { MOST = 60 };

/* The number of bytes, or 0 if the line is wrong. */
static size_t parse(const char *line, uint8_t *bytes)
{
    size_t digits = strcspn(line, "\n");

    if (digits % 2 != 0 || digits < 6 || digits > 2 * MOST) {
        return 0;
    }
    for (size_t i = 0; i < digits; i += 2) {
        unsigned int value = 0;

        if (!isxdigit((unsigned char)line[i]) || !isxdigit((unsigned char)line[i + 1])
            || sscanf(line + i, "%2x", &value) != 1) {
            return 0;
        }
        bytes[i / 2] = (uint8_t)value;
    }
    return digits / 2;
}

static bool is_right(const uint8_t *bytes, size_t size)
{
    return crc16(CRC16_START, bytes, size) == 0;
}

static void examine(uint8_t *bytes, size_t size)
{
    if (is_right(bytes, size)) {
        printf("right\n");
        return;
    }
    for (size_t bit = 0; bit < size * 8; bit++) {
        uint8_t mask = (uint8_t)(1u << bit % 8);

        bytes[bit / 8] ^= mask;
        if (is_right(bytes, size)) {
            printf("repaired: byte %zu bit %zu: ", bit / 8, bit % 8);
            for (size_t i = 0; i < size; i++) {
                printf("%02x", bytes[i]);
            }
            printf("\n");
            return;
        }
        bytes[bit / 8] ^= mask;
    }
    printf("damaged\n");
}

int main(void)
{
    char line[200];
    int number = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        uint8_t bytes[MOST];
        size_t size = parse(line, bytes);

        number++;
        if (size == 0) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
        examine(bytes, size);
    }
    return 0;
}
