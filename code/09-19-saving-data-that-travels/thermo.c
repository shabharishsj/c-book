#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "bytes.h"

enum { HEAD = 8, RECORD = 6, TAIL = 4, MAX_READINGS = 100, VERSION = 1 };
enum { MAX_BYTES = HEAD + MAX_READINGS * RECORD + TAIL };

struct reading {
    uint32_t minute;
    int16_t tenths;
};

enum load_error { LOAD_OK, LOAD_SHORT, LOAD_NOT_OURS, LOAD_VERSION, LOAD_COUNT, LOAD_CHECKSUM };

static uint32_t checksum(const uint8_t *bytes, size_t size)
{
    uint32_t sum = 0;

    for (size_t i = 0; i < size; i++) {
        sum += bytes[i];
    }
    return sum;
}

/* out must have room for MAX_BYTES. Hands back how many were used. */
static size_t encode(const struct reading *r, uint16_t count, uint8_t *out)
{
    size_t used = HEAD;

    memcpy(out, "THRM", 4);
    put_u16(out + 4, VERSION);
    put_u16(out + 6, count);
    for (uint16_t i = 0; i < count; i++) {
        put_u32(out + used, r[i].minute);
        put_u16(out + used + 4, (uint16_t)r[i].tenths);
        used += RECORD;
    }
    put_u32(out + used, checksum(out, used));
    return used + TAIL;
}

/* Trusts nothing. r must have room for MAX_READINGS. */
static enum load_error decode(const uint8_t *in, size_t size, struct reading *r, uint16_t *count)
{
    if (size < HEAD + TAIL) {
        return LOAD_SHORT;
    }
    if (memcmp(in, "THRM", 4) != 0) {
        return LOAD_NOT_OURS;
    }
    if (get_u16(in + 4) != VERSION) {
        return LOAD_VERSION;
    }

    uint16_t n = get_u16(in + 6);

    if (n > MAX_READINGS || size != (size_t)HEAD + (size_t)n * RECORD + TAIL) {
        return LOAD_COUNT;
    }
    if (get_u32(in + size - TAIL) != checksum(in, size - TAIL)) {
        return LOAD_CHECKSUM;
    }
    for (uint16_t i = 0; i < n; i++) {
        const uint8_t *p = in + HEAD + (size_t)i * RECORD;

        r[i].minute = get_u32(p);
        r[i].tenths = (int16_t)get_u16(p + 4);
    }
    *count = n;
    return LOAD_OK;
}

int main(void)
{
    const struct reading readings[] = {{0, 201}, {10, -35}};
    struct reading back[MAX_READINGS] = {{0, 0}};
    uint8_t bytes[MAX_BYTES] = {0};
    uint16_t count = 0;
    size_t size = encode(readings, 2, bytes);

    for (size_t i = 0; i < size; i++) {
        printf("%02x%s", bytes[i], i + 1 == size || i % 8 == 7 ? "\n" : " ");
    }
    printf("result %d", (int)decode(bytes, size, back, &count));
    printf(", %d readings, the second one: %d\n", count, back[1].tenths);

    bytes[9]++;                                 /* one byte is damaged */
    printf("damaged: %d\n", (int)decode(bytes, size, back, &count));
    printf("cut off: %d\n", (int)decode(bytes, size - 1, back, &count));
    return 0;
}
