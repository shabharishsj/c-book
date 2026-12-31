#include <stdio.h>
#include "pins.h"

static void watch(const struct port *p, const char *title, enum outside button)
{
    printf("%-22s", title);
    for (int i = 0; i < 20; i++) {
        printf("%d", read_pin(p, 0, button));
    }
    printf("\n");
}

int main(void)
{
    struct port a = {0};                /* pin 0: input */

    watch(&a, "no pull, released", NOTHING);
    watch(&a, "no pull, pressed", TO_GROUND);
    a.pull = with_pin(a.pull, 0, PULL_UP);
    watch(&a, "pull-up, released", NOTHING);
    watch(&a, "pull-up, pressed", TO_GROUND);
    return 0;
}
