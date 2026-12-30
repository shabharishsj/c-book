#include <stdio.h>
#include <time.h>
#include <unistd.h>

static double wall_seconds(void)
{
    struct timespec now = {0};

    timespec_get(&now, TIME_UTC);
    return (double)now.tv_sec + (double)now.tv_nsec / 1e9;
}

static void work(void)
{
    volatile double x = 0.0;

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
    double wall = wall_seconds();
    clock_t processor = clock();

    run();
    printf("%-9s processor %.2f s, on the wall %.2f s\n", what,
           (double)(clock() - processor) / CLOCKS_PER_SEC,
           wall_seconds() - wall);
}

int main(void)
{
    measure("working:", work);
    measure("sleeping:", rest);
    return 0;
}
