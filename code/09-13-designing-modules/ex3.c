#include <stdbool.h>
#include <stdio.h>

struct time {
    int hour;
    int minute;
};

static struct time alarm_time;
static bool alarm_active;

static void time_print(struct time t)
{
    printf("%02d:%02d\n", t.hour, t.minute);
}

static void alarm_set(struct time t)
{
    alarm_time = t;
    alarm_active = true;
}

/* Returns false, and does not touch *t, if no alarm is set. */
static bool alarm_get(struct time *t)
{
    if (!alarm_active) {
        return false;
    }
    *t = alarm_time;
    return true;
}

static void alarm_print(void)
{
    struct time t = {0};

    if (alarm_get(&t)) {
        printf("alarm ");
        time_print(t);
    } else {
        printf("no alarm\n");
    }
}

int main(void)
{
    time_print((struct time){.hour = 12, .minute = 30});
    alarm_print();
    alarm_set((struct time){.hour = 7});
    alarm_print();
    return 0;
}
