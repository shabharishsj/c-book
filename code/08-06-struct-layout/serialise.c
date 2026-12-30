#include <stdint.h>
#include <stdio.h>

struct sample {
    uint8_t channel;
    uint32_t time;
    uint16_t value;
};

enum { SAMPLE_BYTES = 7 };

static void sample_write(const struct sample *s, uint8_t out[SAMPLE_BYTES])
{
    out[0] = s->channel;
    out[1] = (uint8_t)(s->time & 0xff);
    out[2] = (uint8_t)(s->time >> 8 & 0xff);
    out[3] = (uint8_t)(s->time >> 16 & 0xff);
    out[4] = (uint8_t)(s->time >> 24 & 0xff);
    out[5] = (uint8_t)(s->value & 0xff);
    out[6] = (uint8_t)(s->value >> 8 & 0xff);
}

int main(void)
{
    const struct sample s = {.channel = 3, .time = 1000, .value = 0x1234};
    uint8_t bytes[SAMPLE_BYTES] = {0};

    sample_write(&s, bytes);
    printf("in memory: %zu bytes, sent: %d bytes\n", sizeof s, SAMPLE_BYTES);
    for (int i = 0; i < SAMPLE_BYTES; i++) {
        printf("%02x ", bytes[i]);
    }
    printf("\n");
    return 0;
}
