#include "say.h"

struct reading {
    uint32_t time;
    uint32_t value;
};

/* 0x7E, then the time 1000, then the value 2000 */
_Alignas(4) static uint8_t frame[] = {0x7E, 0xE8, 0x03, 0, 0, 0xD0, 0x07, 0, 0};
struct reading last;

__attribute__((noinline))
static void store(const uint8_t *bytes)
{
    last = *(const struct reading *)(bytes + 1);        /* BROKEN - do not copy */
}

int main(void)
{
    store(frame);
    say_number("time", last.time);
    say_number("value", last.value);
    return 0;
}
