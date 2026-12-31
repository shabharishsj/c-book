#include <stdio.h>
#include "pins.h"

int main(void)
{
    struct port p = {0};

    p.pull = with_pin(p.pull, 0, PULL_DOWN);
    printf("%d\n", read_pin(&p, 0, NOTHING));
    printf("%d\n", read_pin(&p, 0, TO_SUPPLY));

    p.mode = with_pin(p.mode, 1, MODE_OUTPUT);
    p.out = 1u << 1;
    printf("%d\n", read_pin(&p, 1, NOTHING));

    p.open_drain = 1u << 1;
    p.pull = with_pin(p.pull, 1, PULL_UP);
    printf("%d\n", read_pin(&p, 1, NOTHING));
    printf("%d\n", read_pin(&p, 1, TO_GROUND));
    p.out = 0;
    printf("%d\n", read_pin(&p, 1, NOTHING));
    return 0;
}
