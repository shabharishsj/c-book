#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

uint32_t make_colour(uint8_t red, uint8_t green, uint8_t blue)
{
    return ((uint32_t)red << 16) | ((uint32_t)green << 8) | blue;
}

uint8_t red_of(uint32_t colour)
{
    return (uint8_t)(colour >> 16 & 0xFFU);
}

uint8_t green_of(uint32_t colour)
{
    return (uint8_t)(colour >> 8 & 0xFFU);
}

uint8_t blue_of(uint32_t colour)
{
    return (uint8_t)(colour & 0xFFU);
}

uint32_t invert(uint32_t colour)
{
    return colour ^ 0xFFFFFFU;
}

bool is_byte(int value)
{
    return value >= 0 && value <= UINT8_MAX;
}

void test_colours(void)
{
    assert(make_colour(0x12, 0x34, 0x56) == 0x123456);
    assert(red_of(0x123456) == 0x12);
    assert(green_of(0x123456) == 0x34);
    assert(blue_of(0x123456) == 0x56);
    assert(invert(0x000000) == 0xFFFFFF);
    assert(invert(invert(0x123456)) == 0x123456);
}

int main(void)
{
    int red = 0;
    int green = 0;
    int blue = 0;

    test_colours();

    printf("Red, green, blue: ");
    if (scanf("%d %d %d", &red, &green, &blue) != 3 || !is_byte(red) || !is_byte(green)
        || !is_byte(blue)) {
        return 1;
    }

    uint32_t colour = make_colour((uint8_t)red, (uint8_t)green, (uint8_t)blue);
    uint32_t opposite = invert(colour);

    printf("colour:   0x%06X\n", (unsigned int)colour);
    printf("opposite: 0x%06X\n", (unsigned int)opposite);
    printf("green:    %d\n", green_of(opposite));
    return 0;
}
