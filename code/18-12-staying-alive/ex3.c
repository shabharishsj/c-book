#include <stdbool.h>
#include <stdio.h>

enum { LIMIT = 30 };

static int food = LIMIT;

static void feed(void)
{
    food = LIMIT;
}

static void tick(void)
{
    food--;
}

static bool main_round(int ms)
{
    if (ms >= 50) {
        return false;                           /* hangs, does not get further */
    }
    feed();
    return true;
}

int main(void)
{
    for (int ms = 0; ms < 1000; ms++) {
        main_round(ms);
        tick();
        if (food == 0) {
            printf("noticed at %d ms\n", ms + 1);
            return 0;
        }
    }
    printf("never noticed\n");
    return 0;
}
