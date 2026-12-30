#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

struct clock {
    int hour;
    int minute;
};

static int in_minutes(struct clock c)
{
    return c.hour * 60 + c.minute;
}

void clock_forward(struct clock *c, int minutes)
{
    int total = (in_minutes(*c) + minutes) % (24 * 60);

    c->hour = total / 60;
    c->minute = total % 60;
}

bool clock_before(struct clock a, struct clock b)
{
    return in_minutes(a) < in_minutes(b);
}

int main(void)
{
    struct clock c = {23, 50};

    clock_forward(&c, 15);
    assert(c.hour == 0 && c.minute == 5);
    clock_forward(&c, 24 * 60);
    assert(c.hour == 0 && c.minute == 5);
    clock_forward(&c, 125);
    assert(c.hour == 2 && c.minute == 10);

    assert(clock_before((struct clock){9, 59}, (struct clock){10, 0}));
    assert(!clock_before((struct clock){10, 0}, (struct clock){10, 0}));
    printf("All tests passed.\n");
    return 0;
}
