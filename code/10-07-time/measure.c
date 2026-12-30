#include <stdio.h>
#include <time.h>
#include <unistd.h>

static double real_seconds(void)
{
    struct timespec now = {0};

    clock_gettime(CLOCK_MONOTONIC, &now);
    return (double)now.tv_sec + (double)now.tv_nsec / 1e9;
}

static void work(void)
{
    volatile double x = 0.0;            /* volatile: do not leave out the work */

    for (int i = 0; i < 100000000; i++) {
        x = x + 1.0;
    }
}

static void rest(void)
{
    sleep(1);
}

static void measure(const char *what, void (*run)(void))
{
    double real = real_seconds();
    clock_t processor = clock();        /* clock_t: the type of its result */

    run();
    printf("%-9s processor %.2f s, real %.2f s\n", what,
           (double)(clock() - processor) / CLOCKS_PER_SEC,
           real_seconds() - real);
}

int main(void)
{
    measure("working:", work);
    measure("sleeping:", rest);
    return 0;
}
