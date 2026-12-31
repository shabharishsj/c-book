#include <stdio.h>

enum { CAPACITY_UAH = 1000000 };                /* 1000 mAh */

static void show(const char *name, double awake_ms, double sleep_ua, double extra_ua)
{
    double average = (awake_ms * 5000 + (1000 - awake_ms) * sleep_ua) / 1000 + extra_ua;

    printf("%-28s %7.1f uA, %6.1f days\n", name, average, CAPACITY_UAH / average / 24);
}

int main(void)
{
    show("never sleeps", 1000, 0, 0);
    show("wfi with a tick", 2, 1500, 0);
    show("deep sleep", 2, 5, 0);
    show("deep sleep, forgotten pull-up", 2, 5, 330);
    return 0;
}
