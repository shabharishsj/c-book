#include <stdio.h>

static int interruptions(int time, int period)
{
    /* TODO */
    (void)period;
    return time;
}

int main(void)
{
    const int times[] = {0, 1, 9, 10, 11, 30, 31};

    for (int i = 0; i < 7; i++) {
        printf("in %d ms: %d times\n", times[i], interruptions(times[i], 10));
    }
    return 0;
}
