#include <stdio.h>
#include "ns.h"

enum { TIMES = 20 };

#define PERIOD (10 * NS_PER_MS)

/* Takes 5 ms, in place of real work. */
static void work(void)
{
    int64_t end = now_ns(CLOCK_MONOTONIC) + 5 * NS_PER_MS;

    while (now_ns(CLOCK_MONOTONIC) < end) {
        /* busy */
    }
}

static void print_total(const char *name, int64_t start)
{
    int64_t ms = (now_ns(CLOCK_MONOTONIC) - start) / NS_PER_MS;

    printf("%-10s about %lld ms\n", name, (long long)((ms + 25) / 50 * 50));
}

int main(void)
{
    int64_t start = now_ns(CLOCK_MONOTONIC);

    for (int i = 0; i < TIMES; i++) {
        struct timespec pause = to_timespec(PERIOD);

        work();
        nanosleep(&pause, NULL);                /* for 10 ms, from now on */
    }
    print_total("for", start);

    start = now_ns(CLOCK_MONOTONIC);

    int64_t next = start;

    for (int i = 0; i < TIMES; i++) {
        work();
        next += PERIOD;

        struct timespec until = to_timespec(next);

        /* until this moment, no matter what time it is now */
        clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &until, NULL);
    }
    print_total("until", start);
    return 0;
}
