#include <stdio.h>

static int state;                               /* 8 times the value */

static int filter(int raw)
{
    state += raw - state / 8;
    return state / 8;
}

int main(void)
{
    int result = 0;

    for (int i = 0; i < 200; i++) {
        result = filter(1000);
    }
    printf("%d\n", result);
    return 0;
}
