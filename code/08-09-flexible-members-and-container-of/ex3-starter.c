#include <stddef.h>
#include <stdio.h>

struct timer {
    int seconds;
    void (*done)(struct timer *t);
};

struct alarm {
    const char *room;
    const char *text;
    struct timer timer;
};

static void alarm_ring(struct timer *t)
{
    struct alarm *a = (struct alarm *)(t - offsetof(struct alarm, text));

    printf("%s: %s!\n", a->room, a->text);
}

static void timer_run(struct timer *t)
{
    while (t->seconds > 0) {
        t->seconds--;
    }
    t->done(t);
}

int main(void)
{
    struct alarm eggs = {"kitchen", "eggs", {3, alarm_ring}};
    struct timer copy = eggs.timer;

    timer_run(&copy);
    return 0;
}
