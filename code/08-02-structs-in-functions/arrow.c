#include <stdio.h>

struct clock {
    int hour;
    int minute;
};

int main(void)
{
    struct clock kitchen = {10, 30};
    struct clock *p = &kitchen;

    printf("%d %d\n", p.hour, kitchen->minute);
    return 0;
}
