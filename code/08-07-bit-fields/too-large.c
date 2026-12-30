#include <stdio.h>

struct time {
    unsigned int hour : 5;
    unsigned int minute : 6;
};

int main(void)
{
    struct time t = {.hour = 23, .minute = 59};

    for (int i = 0; i < 6; i++) {
        t.minute++;
    }
    printf("%d:%02d\n", t.hour, t.minute);
    return 0;
}
