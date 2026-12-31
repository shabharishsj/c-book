#include <stdio.h>

static int now;                                 /* ms */

static void delay(int ms)
{
    now += ms;
}

/* Sleeps until *due + period, and moves *due along. */
static void delay_until(int *due, int period)
{
    *due += period;
    if (*due > now) {
        now = *due;
    }
}

static void measure(void)
{
    printf("measured at %d\n", now);
    now += 7;
}

static void run_measure(void)
{
    for (int i = 0; i < 5; i++) {
        measure();
        delay(100);
    }
}

int main(void)
{
    int due = 0;

    run_measure();
    now = 0;
    delay_until(&due, 1000);
    printf("end at %d\n", now);
    return 0;
}
