#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static bool parse(const char *text, unsigned long largest, uint32_t *value)
{
    char *end = NULL;

    errno = 0;

    unsigned long n = strtoul(text, &end, 0);

    if (end == text || *end != '\0' || text[0] == '-' || errno != 0 || n > largest) {
        return false;
    }
    *value = (uint32_t)n;
    return true;
}

int main(int argc, char *argv[])
{
    uint32_t value = 0;
    uint32_t high = 0;
    uint32_t low = 0;

    if (argc != 4 || !parse(argv[1], UINT32_MAX, &value) || !parse(argv[2], 31, &high)
        || !parse(argv[3], 31, &low) || high < low) {
        fprintf(stderr, "Usage: ex4 VALUE HIGH LOW\n");
        return 2;
    }

    uint32_t width = high - low + 1;
    uint32_t field = value >> low & (UINT32_MAX >> (32 - width));

    printf("0x%X %u ", (unsigned)field, (unsigned)field);
    for (uint32_t i = width; i > 0; i--) {
        putchar(field >> (i - 1) & 1u ? '1' : '0');
    }
    printf("\n");
    return 0;
}
