#include <stdio.h>

static int alarm_hour = -1;
static int alarm_minute;

/* minute, hour */
static void clock_print(int minute, int hour)
{
    printf("%02d:%02d\n", hour, minute);
}

static void alarm_set(int hour, int minute)
{
    alarm_hour = hour;
    alarm_minute = minute;
}

/* Returns the hour. Minutes are in *minute. If there is no alarm, -1. */
static int alarm_get(int *minute)
{
    *minute = alarm_minute;
    return alarm_hour;
}

int main(void)
{
    int minute = 0;

    clock_print(12, 30);

    int hour = alarm_get(&minute);

    printf("alarm ");
    clock_print(hour, minute);

    alarm_set(7, 0);
    hour = alarm_get(&minute);
    printf("alarm ");
    clock_print(hour, minute);
    return 0;
}
