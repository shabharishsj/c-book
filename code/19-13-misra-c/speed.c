/* BROKEN - do not copy */
#include <stdint.h>
#include <stdio.h>

static int16_t limit_speed(int16_t wanted, uint8_t mode)
{
    int16_t limit = 130;

    if (mode == 1)
        limit = 030;                    /* in front of a school */
    if (mode == 2)
        limit = 50;                     /* in a town */
    switch (mode) {
    case 3:                             /* reverse gear */
        limit = 10;
    case 4:                             /* being towed */
        limit = 50;
        break;
    }
    return wanted < limit ? wanted : limit;
}

int main(void)
{
    for (int i = 0; i < 6; i++) {
        printf("mode %d: %d\n", i, limit_speed(100, (uint8_t)i));
    }
    return 0;
}
