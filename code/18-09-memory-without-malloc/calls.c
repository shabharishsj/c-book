#include "say.h"

__attribute__((noinline)) static uint32_t checksum(const uint8_t *data, uint32_t size)
{
    uint32_t sum = 0;

    for (uint32_t i = 0; i < size; i++) {
        sum = sum * 31 + data[i];
    }
    return sum;
}

__attribute__((noinline)) static uint32_t pack(uint32_t value)
{
    volatile uint8_t packet[64];

    for (uint32_t i = 0; i < sizeof packet; i++) {
        packet[i] = (uint8_t)(value + i);
    }
    return checksum((const uint8_t *)packet, sizeof packet);
}

__attribute__((noinline)) static uint32_t report(void)
{
    volatile uint32_t values[8];

    for (uint32_t i = 0; i < 8; i++) {
        values[i] = pack(i);
    }
    return values[7];
}

int main(void)
{
    say(report() != 0 ? "sent\n" : "empty\n");
    return 0;
}
