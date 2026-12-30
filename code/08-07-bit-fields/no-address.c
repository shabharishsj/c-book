#include <stdio.h>

struct time {
    unsigned int hour : 5;
    unsigned int minute : 6;
};

int main(void)
{
    struct time t = {0};

    if (scanf("%u", &t.hour) == 1) {
        printf("%d\n", t.hour);
    }
    return 0;
}
