#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "bytes.h"

enum { HEAD = 8, RECORD = 6, TAIL = 4, READINGS = 3, VERSION = 1 };
enum { SIZE = HEAD + READINGS * RECORD + TAIL };

typedef uint32_t Checksum(const uint8_t *bytes, size_t size);

static uint32_t simple_sum(const uint8_t *bytes, size_t size)
{
    uint32_t sum = 0;

    for (size_t i = 0; i < size; i++) {
        sum += bytes[i];
    }
    return sum;
}

static uint32_t better_sum(const uint8_t *bytes, size_t size)
{
    uint32_t sum = 1;

    for (size_t i = 0; i < size; i++) {
        sum = sum * 31 + bytes[i];
    }
    return sum;
}

static void build(uint8_t *out, Checksum *checksum)
{
    static const uint32_t minutes[READINGS] = {0, 10, 20};
    static const uint16_t tenths[READINGS] = {201, 205, 198};

    memcpy(out, "THRM", 4);
    put_u16(out + 4, VERSION);
    put_u16(out + 6, READINGS);
    for (int i = 0; i < READINGS; i++) {
        put_u32(out + HEAD + i * RECORD, minutes[i]);
        put_u16(out + HEAD + i * RECORD + 4, tenths[i]);
    }
    put_u32(out + SIZE - TAIL, checksum(out, SIZE - TAIL));
}

static bool accepts(const uint8_t *in, size_t size, Checksum *checksum)
{
    return size >= HEAD + TAIL && memcmp(in, "THRM", 4) == 0
           && get_u16(in + 4) == VERSION
           && size == (size_t)HEAD + (size_t)get_u16(in + 6) * RECORD + TAIL
           && get_u32(in + size - TAIL) == checksum(in, size - TAIL);
}

static void attack(const char *title, Checksum *checksum)
{
    uint8_t good[SIZE] = {0};
    uint8_t copy[SIZE] = {0};
    int cut = 0;
    int changed = 0;
    int swapped = 0;

    build(good, checksum);
    for (size_t n = 0; n < SIZE; n++) {
        cut += accepts(good, n, checksum);
    }
    for (size_t i = 0; i < SIZE; i++) {
        for (int add = 1; add < 256; add++) {
            memcpy(copy, good, SIZE);
            copy[i] = (uint8_t)(copy[i] + add);
            changed += accepts(copy, SIZE, checksum);
        }
    }
    for (size_t i = 0; i + 1 < SIZE; i++) {
        memcpy(copy, good, SIZE);
        copy[i] = good[i + 1];
        copy[i + 1] = good[i];
        swapped += good[i] != good[i + 1] && accepts(copy, SIZE, checksum);
    }
    printf("%s\n", title);
    printf("  cut off: %d accepted\n", cut);
    printf("  one byte changed: %d accepted\n", changed);
    printf("  swapped: %d accepted\n", swapped);
}

int main(void)
{
    attack("simple sum", simple_sum);
    attack("better sum", better_sum);
    return 0;
}
