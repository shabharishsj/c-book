#include <assert.h>
#include <stdint.h>
#include <stdio.h>

struct colour {
    uint8_t red;
    uint8_t green;
    uint8_t blue;
};

static uint16_t rgb565_pack(struct colour c)
{
    return (uint16_t)((c.red >> 3) << 11 | (c.green >> 2) << 5 | c.blue >> 3);
}

static struct colour rgb565_unpack(uint16_t packed)
{
    return (struct colour){
        .red = (uint8_t)((packed >> 11 & 0x1f) << 3),
        .green = (uint8_t)((packed >> 5 & 0x3f) << 2),
        .blue = (uint8_t)((packed & 0x1f) << 3)
    };
}

int main(void)
{
    assert(rgb565_pack((struct colour){255, 255, 255}) == 0xffff);
    assert(rgb565_pack((struct colour){0, 0, 0}) == 0);

    uint16_t packed = rgb565_pack((struct colour){255, 128, 64});
    struct colour c = rgb565_unpack(packed);

    printf("%04x\n", packed);
    printf("%d %d %d\n", c.red, c.green, c.blue);
    return 0;
}
