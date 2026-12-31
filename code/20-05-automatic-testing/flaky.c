/* BROKEN - do not copy */
#include <stdio.h>
#include <time.h>

/* The function that should be tested: how many ms have passed? */
static long elapsed_ms(struct timespec from, struct timespec to)
{
    return (to.tv_nsec - from.tv_nsec) / 1000000;
}

int main(void)
{
    int failed = 0;

    for (int run = 0; run < 2000; run++) {
        struct timespec start;
        struct timespec end;

        timespec_get(&start, TIME_UTC);
        do {
            timespec_get(&end, TIME_UTC);
        } while (end.tv_nsec / 1000000 == start.tv_nsec / 1000000);
        if (elapsed_ms(start, end) < 0) {
            failed++;
        }
    }
    printf("%s\n", failed == 0 ? "never failed" : "failed now and then");
    return failed == 0 ? 0 : 1;
}
