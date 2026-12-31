#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { PER_RECORD = 16 };

static bool parse(const char *text, uint32_t *value)
{
    char *end = NULL;

    errno = 0;

    unsigned long n = strtoul(text, &end, 16);

    if (end == text || *end != '\0' || text[0] == '-' || errno != 0 || n > UINT32_MAX) {
        return false;
    }
    *value = (uint32_t)n;
    return true;
}

static void record(unsigned int type, uint32_t address, const uint8_t *bytes, int count)
{
    unsigned int high = address >> 8 & 0xFFu;
    unsigned int low = address & 0xFFu;
    unsigned int sum = (unsigned int)count + high + low + type;

    printf(":%02X%02X%02X%02X", (unsigned)count, high, low, type);
    for (int i = 0; i < count; i++) {
        printf("%02X", (unsigned)bytes[i]);
        sum += bytes[i];
    }
    printf("%02X\n", (0u - sum) & 0xFFu);
}

/* A data record, and before it the upper bits if they have changed. */
static void data(uint32_t address, const uint8_t *bytes, int count, uint32_t *upper)
{
    uint32_t now = address >> 16;

    if (now != *upper) {
        const uint8_t two[2] = {(uint8_t)(now >> 8), (uint8_t)now};

        record(4, 0, two, 2);
        *upper = now;
    }
    record(0, address, bytes, count);
}

int main(int argc, char *argv[])
{
    uint8_t bytes[PER_RECORD];
    uint32_t begin = 0;                         /* the address of bytes[0] */
    uint32_t upper = 0;
    int count = 0;
    int c = 0;

    if (argc != 2 || !parse(argv[1], &begin)) {
        fprintf(stderr, "Usage: ex5 ADDRESS\n");
        return 2;
    }

    uint64_t next = begin;                      /* 64 bits: may be one too far */

    while ((c = getchar()) != EOF) {
        if (next > UINT32_MAX) {
            fprintf(stderr, "too long\n");
            return 1;
        }
        bytes[count] = (uint8_t)c;
        count++;
        next++;
        if (count == PER_RECORD || (next & 0xFFFFu) == 0) {
            data(begin, bytes, count, &upper);
            begin = (uint32_t)next;
            count = 0;
        }
    }
    if (count > 0) {
        data(begin, bytes, count, &upper);
    }
    record(1, 0, NULL, 0);
    return 0;
}
