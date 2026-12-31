#include <stdint.h>
#include <stdio.h>

static int32_t state;                           /* in 256ths */

/* Moves by 1/32 of the distance at each call. */
static int32_t filter(int32_t x)
{
    state += (x * 256 - state) / 32;
    return (state + (state >= 0 ? 128 : -128)) / 256;
}

int main(void)
{
    int32_t y = 0;

    for (int i = 0; i < 500; i++) {
        y = filter(1000);
    }
    printf("%d\n", (int)y);
    for (int i = 0; i < 500; i++) {
        y = filter(-20);
    }
    printf("%d\n", (int)y);
    return 0;
}
