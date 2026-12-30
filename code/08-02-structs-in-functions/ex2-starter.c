#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

struct clock {
    int hour;
    int minute;
};

void clock_forward(struct clock *c, int minutes)
{
}

bool clock_before(struct clock a, struct clock b)
{
    return false;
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
