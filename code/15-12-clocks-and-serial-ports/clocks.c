#include <stdio.h>
#include "ns.h"

int main(void)
{
    struct timespec pause = {.tv_nsec = 200 * NS_PER_MS};
    int64_t wall = now_ns(CLOCK_MONOTONIC);
    int64_t work = now_ns(CLOCK_PROCESS_CPUTIME_ID);

    nanosleep(&pause, NULL);
    wall = now_ns(CLOCK_MONOTONIC) - wall;
    work = now_ns(CLOCK_PROCESS_CPUTIME_ID) - work;
    printf("waited at least 200 ms: %s\n", wall >= 200 * NS_PER_MS ? "yes" : "no");
    printf("worked more than 50 ms: %s\n", work > 50 * NS_PER_MS ? "yes" : "no");
    return 0;
}
