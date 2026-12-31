#include <stdio.h>
#include "pins.h"

int main(void)
{
    /* two chips with open-drain at the same wire */
    struct port a = {.mode = MODE_OUTPUT, .open_drain = 1, .pull = PULL_UP};
    struct port b = {.mode = MODE_OUTPUT, .open_drain = 1};

    printf("A B | wire\n");
    for (uint32_t i = 0; i < 4; i++) {
        a.out = i >> 1;
        b.out = i & 1;
        /* b pulls from outside, seen from a */
        printf("%u %u | %d\n", (unsigned)a.out, (unsigned)b.out,
               read_pin(&a, 0, b.out == 0 ? TO_GROUND : NOTHING));
    }
    return 0;
}
