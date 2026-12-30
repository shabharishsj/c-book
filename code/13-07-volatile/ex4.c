#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

static uint64_t now = 0;                /* plays the clock */

static uint32_t read_high(void)
{
    uint32_t half = (uint32_t)(now >> 32);

    now++;
    return half;
}

static uint32_t read_low(void)
{
    uint32_t half = (uint32_t)now;

    now++;
    return half;
}

static uint64_t read_time(void)
{
    uint32_t high = 0;
    uint32_t low = 0;
    uint32_t again = read_high();

    do {
        high = again;
        low = read_low();
        again = read_high();
    } while (high != again);
    return (uint64_t)high << 32 | low;
}

int main(void)
{
    while (scanf("%" SCNx64, &now) == 1) {
        printf("%016" PRIx64 "\n", read_time());
    }
    return 0;
}
