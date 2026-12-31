#include <stdint.h>
#include <stdio.h>
#include <string.h>

struct weather {
    int16_t temperature;
    uint16_t pressure;
};

static struct weather decode(const uint8_t bytes[4])
{
    struct weather w;

    memcpy(&w, bytes, sizeof w);
    return w;
}

int main(void)
{
    const uint8_t messages[][4] = {{0x00, 0xC5, 0x03, 0xF5}, {0xFE, 0xD4, 0x03, 0xDE}};

    for (int i = 0; i < 2; i++) {
        struct weather w = decode(messages[i]);

        printf("%.1f degrees, %u hPa\n", w.temperature / 10.0, w.pressure);
    }
    return 0;
}
