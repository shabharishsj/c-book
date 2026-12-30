#include <stdio.h>

struct clock {
    int hour;
    int minute;
};

int main(void)
{
    struct clock *c;

    c->hour = 10;
    printf("%d\n", c->hour);
    return 0;
}
