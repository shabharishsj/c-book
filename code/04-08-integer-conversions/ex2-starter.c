#include <assert.h>
#include <stdint.h>
#include <stdio.h>

uint8_t mix(uint8_t a, uint8_t b)
{
    return a;
}

uint8_t brighter(uint8_t colour)
{
    return colour;
}

int main(void)
{
    assert(mix(0, 100) == 50);
    assert(mix(200, 250) == 225);
    assert(mix(255, 255) == 255);
    assert(brighter(100) == 150);
    assert(brighter(205) == 255);
    assert(brighter(230) == 255);
    printf("All tests passed.\n");
    return 0;
}
