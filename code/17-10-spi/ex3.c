#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

static bool selected;
static int count;

static void cs(bool low)
{
    if (low && !selected) {
        count = 0;                              /* a new message */
    }
    selected = low;
}

/* The sensor: first byte is the register, then its content, then the next. */
static uint8_t exchange(uint8_t out)
{
    static const uint8_t registers[4] = {0x33, 0x41, 0x52, 0x63};
    static uint8_t place;
    uint8_t back = 0xFF;

    if (!selected) {
        return back;
    }
    if (count == 0) {
        place = out;
    } else {
        back = registers[place % 4];
        place++;
    }
    count++;
    return back;
}

static uint8_t read_register(uint8_t number)
{
    uint8_t value = 0;

    cs(true);
    exchange(number);
    value = exchange(0xFF);
    cs(false);
    return value;
}

int main(void)
{
    printf("%02X\n", (unsigned)read_register(0));
    printf("%02X\n", (unsigned)read_register(3));
    return 0;
}
