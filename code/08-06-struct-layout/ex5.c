#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

enum { SAMPLE_BYTES = 8 };

struct sample {
    uint32_t time;
    int16_t value;
    uint8_t channel;
    bool valid;
};

static size_t sample_pack(const struct sample *s, uint8_t *out, size_t size)
{
    if (size < SAMPLE_BYTES) {
        return 0;
    }

    uint16_t value = (uint16_t)s->value;

    out[0] = s->channel;
    out[1] = (uint8_t)(s->time >> 24 & 0xff);
    out[2] = (uint8_t)(s->time >> 16 & 0xff);
    out[3] = (uint8_t)(s->time >> 8 & 0xff);
    out[4] = (uint8_t)(s->time & 0xff);
    out[5] = (uint8_t)(value >> 8);
    out[6] = (uint8_t)(value & 0xff);
    out[7] = s->valid ? 1 : 0;
    return SAMPLE_BYTES;
}

static bool sample_unpack(struct sample *s, const uint8_t *in, size_t size)
{
    if (size < SAMPLE_BYTES || in[7] > 1) {
        return false;
    }

    int32_t value = in[5] * 256 + in[6];

    if (value >= 0x8000) {
        value -= 0x10000;
    }
    *s = (struct sample){
        .channel = in[0],
        .time = (uint32_t)in[1] << 24 | (uint32_t)in[2] << 16
                | (uint32_t)in[3] << 8 | in[4],
        .value = (int16_t)value,
        .valid = in[7] == 1
    };
    return true;
}

int main(void)
{
    static const uint8_t expected[SAMPLE_BYTES] = {
        0x01, 0x01, 0x02, 0x03, 0x04, 0xff, 0xfe, 0x01
    };
    const struct sample s = {
        .channel = 1, .time = 0x01020304, .value = -2, .valid = true
    };
    struct sample back = {0};
    uint8_t bytes[SAMPLE_BYTES] = {0};

    assert(sample_pack(&s, bytes, 7) == 0);
    assert(sample_pack(&s, bytes, sizeof bytes) == SAMPLE_BYTES);
    for (int i = 0; i < SAMPLE_BYTES; i++) {
        assert(bytes[i] == expected[i]);
        printf("%02x ", bytes[i]);
    }
    printf("\n");

    assert(sample_unpack(&back, bytes, sizeof bytes));
    assert(back.channel == s.channel && back.time == s.time);
    assert(back.value == s.value && back.valid == s.valid);
    assert(!sample_unpack(&back, bytes, 7));
    bytes[7] = 2;
    assert(!sample_unpack(&back, bytes, sizeof bytes));
    return 0;
}
