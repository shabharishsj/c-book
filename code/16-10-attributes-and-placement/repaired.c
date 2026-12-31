#include "say.h"

struct reading {
    uint32_t time;
    uint32_t value;
};

_Alignas(4) static uint8_t frame[] = {0x7E, 0xE8, 0x03, 0, 0, 0xD0, 0x07, 0, 0};
struct reading last;

static uint32_t read_u32(const uint8_t *bytes)
{
    return bytes[0] | (uint32_t)bytes[1] << 8 | (uint32_t)bytes[2] << 16
           | (uint32_t)bytes[3] << 24;
}

static void store(const uint8_t *bytes)
{
    last.time = read_u32(bytes + 1);
    last.value = read_u32(bytes + 5);
}

int main(void)
{
    store(frame);
    say_number("time", last.time);
    say_number("value", last.value);
    return 0;
}
