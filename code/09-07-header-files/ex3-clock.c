#include "ex3-clock.h"

#include <stdio.h>

enum { MINUTES_PER_DAY = 24 * 60 };

void clock_forward(struct clock *c, int minutes)
{
    int total = (c->hour * 60 + c->minute + minutes) % MINUTES_PER_DAY;

    c->hour = total / 60;
    c->minute = total % 60;
}

void clock_print(const struct clock *c)
{
    printf("%02d:%02d\n", c->hour, c->minute);
}
