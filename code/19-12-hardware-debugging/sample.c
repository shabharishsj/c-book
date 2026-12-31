#include <stdio.h>

/* A signal that is high for 3 us and low for 7 us, again and again. */
static int signal_at(int time_us)
{
    return time_us % 10 < 3;
}

static void record(int every_us)
{
    printf("every %2d us: ", every_us);
    for (int time = 0; time < 120; time += every_us) {
        putchar(signal_at(time) ? '#' : '_');
    }
    putchar('\n');
}

int main(void)
{
    record(1);
    record(4);
    record(9);
    return 0;
}
