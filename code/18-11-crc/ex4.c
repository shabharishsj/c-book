#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct crc {
    int width;
    uint32_t polynomial;
    uint32_t start;
    bool reflected;
    uint32_t end;
};

static uint32_t reflect(uint32_t value, int width)
{
    uint32_t result = 0;

    for (int i = 0; i < width; i++) {
        result = result << 1 | (value >> i & 1u);
    }
    return result;
}

static uint32_t calculate(const struct crc *c, const char *text)
{
    int gap = 32 - c->width;
    uint32_t crc = c->reflected ? reflect(c->start, c->width) : c->start << gap;
    uint32_t p = c->reflected ? reflect(c->polynomial, c->width) : c->polynomial << gap;

    for (; *text != '\0'; text++) {
        uint32_t byte = (unsigned char)*text;

        crc ^= c->reflected ? byte : byte << 24;
        for (int bit = 0; bit < 8; bit++) {
            if (c->reflected) {
                crc = crc & 1u ? crc >> 1 ^ p : crc >> 1;
            } else {
                crc = crc & 0x80000000 ? crc << 1 ^ p : crc << 1;
            }
        }
    }
    return (c->reflected ? crc : crc >> gap) ^ c->end;
}

static bool parse_hex(const char *text, int width, uint32_t *value)
{
    char *end = NULL;
    unsigned long long n = strtoull(text, &end, 16);

    *value = (uint32_t)n;
    return end != text && *end == '\0' && text[0] != '-' && n < 1ull << width;
}

int main(int argc, char *argv[])
{
    struct crc c = {0};
    char line[202];

    if (argc == 6) {
        c.width = strcmp(argv[1], "8") == 0    ? 8
                  : strcmp(argv[1], "16") == 0 ? 16
                  : strcmp(argv[1], "32") == 0 ? 32
                                               : 0;
        c.reflected = strcmp(argv[4], "yes") == 0;
    }
    if (c.width == 0 || (!c.reflected && strcmp(argv[4], "no") != 0)
        || !parse_hex(argv[2], c.width, &c.polynomial) || !parse_hex(argv[3], c.width, &c.start)
        || !parse_hex(argv[5], c.width, &c.end)) {
        fprintf(stderr, "Usage: ex4 WIDTH POLYNOMIAL START REFLECTED END\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        line[strcspn(line, "\n")] = '\0';
        printf("%0*X\n", c.width / 4, (unsigned)calculate(&c, line));
    }
    return 0;
}
