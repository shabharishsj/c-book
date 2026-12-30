#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { ROOM = 100 };

struct timer {
    int at;                     /* second */
    int number;                 /* order of arrival */
    const char *what;
};

struct timers {
    struct timer items[ROOM];
    int count;
    int next_number;
};

/* Does a come before b? With equal times, the older one. */
static bool before(const struct timer *a, const struct timer *b)
{
    return a->at != b->at ? a->at < b->at : a->number < b->number;
}

static void swap(struct timer *a, struct timer *b)
{
    struct timer help = *a;

    *a = *b;
    *b = help;
}

static bool timer_add(struct timers *t, int at, const char *what)
{
    if (t->count == ROOM) {
        return false;
    }

    int i = t->count++;

    t->items[i] = (struct timer){.at = at, .number = t->next_number++, .what = what};
    while (i > 0 && before(&t->items[i], &t->items[(i - 1) / 2])) {
        swap(&t->items[i], &t->items[(i - 1) / 2]);
        i = (i - 1) / 2;
    }
    return true;
}

static bool timer_next(struct timers *t, struct timer *first)
{
    if (t->count == 0) {
        return false;
    }
    *first = t->items[0];
    t->items[0] = t->items[--t->count];
    for (int i = 0;;) {
        int best = i;

        for (int child = 2 * i + 1; child <= 2 * i + 2; child++) {
            if (child < t->count && before(&t->items[child], &t->items[best])) {
                best = child;
            }
        }
        if (best == i) {
            return true;
        }
        swap(&t->items[i], &t->items[best]);
        i = best;
    }
}

int main(void)
{
    static struct timers t;
    struct timer due;

    timer_add(&t, 10, "read the sensor");
    timer_add(&t, 60, "send the report");
    timer_add(&t, 25, "check the battery");
    while (timer_next(&t, &due)) {
        printf("%3d s: %s\n", due.at, due.what);
        if (due.at < 30 && strcmp(due.what, "read the sensor") == 0) {
            timer_add(&t, due.at + 10, due.what);   /* again in 10 seconds */
        }
    }
    return 0;
}
