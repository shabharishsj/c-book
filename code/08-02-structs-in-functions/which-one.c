#include <stdio.h>

struct clock {
    int hour;
    int minute;
};

void forward_a(struct clock c)
{
    c.minute += 5;
}

void forward_b(struct clock *c)
{
    c->minute += 5;
}

int main(void)
{
    struct clock kitchen = {10, 30};

    forward_a(kitchen);
    printf("%02d:%02d\n", kitchen.hour, kitchen.minute);
    forward_b(&kitchen);
    printf("%02d:%02d\n", kitchen.hour, kitchen.minute);
    return 0;
}
