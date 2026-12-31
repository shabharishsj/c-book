#include <stdint.h>
#include <stdio.h>

static uint16_t compare;                        /* 0 to 256: too many for 8 bits */

static void set(int percent)
{
    compare = (uint16_t)(percent * 256 / 100);
}

/* The hardware: the counter goes from 0 to 255. */
static int beats_on(void)
{
    int on = 0;

    for (int counter = 0; counter < 256; counter++) {
        on += counter < compare;
    }
    return on;
}

int main(void)
{
    set(0);
    printf("%d ", beats_on());
    set(50);
    printf("%d ", beats_on());
    set(100);
    printf("%d\n", beats_on());
    return 0;
}
