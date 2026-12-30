#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "bytes.h"

enum { SIZE_V1 = 7, SIZE_V2 = 11, DEFAULT_STATION = 100000 };

struct radio {
    uint8_t volume;             /* 0 to 10 */
    uint32_t station;           /* kilohertz */
};

/* Always writes version 2. */
static void encode(const struct radio *r, uint8_t out[SIZE_V2])
{
    memcpy(out, "RADI", 4);
    put_u16(out + 4, 2);
    out[6] = r->volume;
    put_u32(out + 7, r->station);
}

/* Reads versions 1 and 2. *r is changed only for a good file. */
static bool decode(const uint8_t *in, size_t size, struct radio *r)
{
    struct radio result = {.station = DEFAULT_STATION};

    if (size < SIZE_V1 || memcmp(in, "RADI", 4) != 0) {
        return false;
    }

    uint16_t version = get_u16(in + 4);

    if (!(version == 1 && size == SIZE_V1) && !(version == 2 && size == SIZE_V2)) {
        return false;
    }
    result.volume = in[6];
    if (version == 2) {
        result.station = get_u32(in + 7);
    }
    if (result.volume > 10) {
        return false;
    }
    *r = result;
    return true;
}

int main(void)
{
    const struct radio original = {.volume = 7, .station = 98500};
    const uint8_t old_file[] = {'R', 'A', 'D', 'I', 1, 0, 4};
    struct radio r = {0};
    uint8_t bytes[SIZE_V2] = {0};

    encode(&original, bytes);
    assert(decode(bytes, sizeof bytes, &r));
    assert(r.volume == 7 && r.station == 98500);

    assert(decode(old_file, sizeof old_file, &r));
    assert(r.volume == 4 && r.station == DEFAULT_STATION);

    for (size_t n = 0; n < sizeof bytes; n++) {
        assert(!decode(bytes, n, &r));
    }
    for (size_t i = 0; i < sizeof bytes; i++) {
        printf("%02x%s", bytes[i], i + 1 < sizeof bytes ? " " : "\n");
    }
    bytes[4] = 3;
    assert(!decode(bytes, sizeof bytes, &r));
    return 0;
}
