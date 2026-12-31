#include <stdio.h>

struct task {
    const char *name;
    int period;                         /* all times in ms */
    int work;                           /* in the worst case */
    int deadline;
};

/* The worst response time of tasks[i]. The more important tasks stand before
   it. Returns -1 if the deadline is missed. */
static int response_of(const struct task tasks[], int i)
{
    int r = tasks[i].work;

    for (;;) {
        int next = tasks[i].work;

        for (int k = 0; k < i; k++) {
            int times = (r + tasks[k].period - 1) / tasks[k].period;    /* rounded up */

            next += times * tasks[k].work;
        }
        if (next > tasks[i].deadline) {
            return -1;
        }
        if (next == r) {
            return r;                   /* nothing has changed */
        }
        r = next;
    }
}

static void check(const char *title, const struct task tasks[], int count)
{
    double load = 0;

    printf("%s\n", title);
    for (int i = 0; i < count; i++) {
        int r = response_of(tasks, i);

        load += (double)tasks[i].work / tasks[i].period;
        if (r < 0) {
            printf("  %s: LATE\n", tasks[i].name);
        } else {
            printf("  %s: %d of %d ms\n", tasks[i].name, r, tasks[i].deadline);
        }
    }
    printf("  load %.0f%%\n", 100 * load);
}

int main(void)
{
    const struct task device[] = {
        {"valve", 10, 1, 5}, {"buttons", 50, 2, 50}, {"display", 200, 30, 200}
    };
    const struct task wrong[] = {{"camera", 100, 40, 100}, {"motor", 50, 25, 50}};
    const struct task right[] = {{"motor", 50, 25, 50}, {"camera", 100, 40, 100}};

    check("valve, buttons, display", device, 3);
    check("camera first", wrong, 2);
    check("motor first", right, 2);
    return 0;
}
