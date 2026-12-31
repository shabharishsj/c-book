#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { MOST = 255 + 5, LINE = 2 * MOST + 10 };

struct area {
    uint32_t begin;
    uint32_t length;
};

/* The number of bytes, or -1 for a wrong line. */
static int parse(const char *line, uint8_t *bytes)
{
    size_t digits = 0;

    if (line[0] != ':') {
        return -1;
    }
    line++;
    digits = strspn(line, "0123456789ABCDEFabcdef");
    if (digits % 2 != 0 || digits < 10 || digits / 2 > MOST
        || line[digits + strspn(line + digits, "\r\n")] != '\0') {
        return -1;
    }
    for (size_t i = 0; i < digits / 2; i++) {
        unsigned int byte = 0;

        sscanf(line + 2 * i, "%2x", &byte);
        bytes[i] = (uint8_t)byte;
    }
    return bytes[0] + 5 == (int)(digits / 2) ? (int)(digits / 2) : -1;
}

static bool checksum_ok(const uint8_t *bytes, int count)
{
    unsigned int sum = 0;

    for (int i = 0; i < count; i++) {
        sum += bytes[i];
    }
    return (sum & 0xFFu) == 0;
}

static void print(const struct area *a)
{
    if (a->length > 0) {
        printf("0x%08X: %u bytes\n", (unsigned)a->begin, (unsigned)a->length);
    }
}

int main(void)
{
    char line[LINE];
    uint8_t bytes[MOST];
    struct area area = {0, 0};
    uint32_t upper = 0;
    unsigned int total = 0;
    int number = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        int count = parse(line, bytes);

        number++;
        if (count == -1) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 1;
        }
        if (!checksum_ok(bytes, count)) {
            fprintf(stderr, "line %d: checksum\n", number);
            return 1;
        }

        uint32_t length = bytes[0];
        uint32_t address = upper | (uint32_t)bytes[1] << 8 | bytes[2];

        switch (bytes[3]) {
        case 0:
            if (length > 0 && address != area.begin + area.length) {
                print(&area);
                area.begin = address;
                area.length = 0;
            }
            area.length += length;
            total += length;
            break;
        case 1:
            print(&area);
            printf("total %u bytes\n", total);
            return 0;
        case 4:
            if (length != 2) {
                fprintf(stderr, "line %d: wrong\n", number);
                return 1;
            }
            upper = (uint32_t)bytes[4] << 24 | (uint32_t)bytes[5] << 16;
            break;
        case 3:
        case 5:
            break;
        default:
            fprintf(stderr, "line %d: wrong\n", number);
            return 1;
        }
    }
    fprintf(stderr, "no end\n");
    return 1;
}
