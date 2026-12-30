#include <stdio.h>

struct clock {
    int hour;
    int minute;
};

struct meeting {
    const char *title;
    struct clock start;
    struct clock end;
};

static int minutes(struct clock c)
{
    return c.hour * 60 + c.minute;
}

int duration(const struct meeting *m)
{
    return minutes(m->end) - minutes(m->start);
}

int main(void)
{
    struct meeting m = {
        .title = "Planning",
        .start = {9, 30},
        .end = {.hour = 11, .minute = 15}
    };

    m.end.hour = 12;
    printf("%s: %d minutes\n", m.title, duration(&m));
    return 0;
}
