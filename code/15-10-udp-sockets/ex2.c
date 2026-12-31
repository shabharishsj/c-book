#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

struct state {
    uint8_t device;
    uint16_t voltage;
    int16_t current;
};

static void pack(const struct state *s, uint8_t bytes[5])
{
    uint16_t current = (uint16_t)s->current;

    bytes[0] = s->device;
    bytes[1] = (uint8_t)(s->voltage >> 8);
    bytes[2] = (uint8_t)s->voltage;
    bytes[3] = (uint8_t)(current >> 8);
    bytes[4] = (uint8_t)current;
}

static bool unpack(struct state *s, const uint8_t *bytes, size_t size)
{
    if (size != 5) {
        return false;
    }
    s->device = bytes[0];
    s->voltage = (uint16_t)(bytes[1] << 8 | bytes[2]);
    s->current = (int16_t)(uint16_t)(bytes[3] << 8 | bytes[4]);
    return true;
}

int main(void)
{
    struct state s = {.device = 3, .voltage = 3700, .current = -250};
    struct state copy = {0};
    uint8_t bytes[5];

    pack(&s, bytes);
    for (int i = 0; i < 5; i++) {
        printf("%02x ", bytes[i]);
    }
    printf("\n");
    if (unpack(&copy, bytes, sizeof bytes)) {
        printf("%d %u %d\n", copy.device, copy.voltage, copy.current);
    }
    printf("%s\n", unpack(&copy, bytes, 4) ? "accepted" : "refused");
    return 0;
}
