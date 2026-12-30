#include "ex3-clock-starter.h"

void clock_forward(struct clock *c, int minutes)
{
    int total = (c->hour * 60 + c->minute + minutes) % minutes_per_day;

    c->hour = total / 60;
    c->minute = total % 60;
}

void clock_print(const struct clock *c)
{
    printf("%02d:%02d\n", c->hour, c->minute);
}
