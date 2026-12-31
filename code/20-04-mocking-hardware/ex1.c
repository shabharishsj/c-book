#include <stdbool.h>
#include <stdio.h>

static int played_hour;

static int clock_hour(void)             /* takes the place of the real clock */
{
    return played_hour;
}

static bool lamp_wanted(void)
{
    int hour = clock_hour();

    return hour >= 20 || hour < 6;
}

int main(void)
{
    int hours_on = 0;

    for (played_hour = 0; played_hour < 24; played_hour++) {
        if (lamp_wanted()) {
            hours_on++;
        }
    }
    printf("on for %d hours\n", hours_on);
    return 0;
}
