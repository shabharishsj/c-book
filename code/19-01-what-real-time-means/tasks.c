#include <stdio.h>

struct task {
    const char *name;
    int period;
    int work;
    int deadline;
    int due;
    int left;                           /* so much is still to be done */
    int worst;
};

enum { COUNT = 3, TIME = 1000, SHOWN = 60 };

int main(void)
{
    struct task tasks[COUNT] = {        /* the most important one first */
        {.name = "valve", .period = 10, .work = 1, .deadline = 5},
        {.name = "buttons", .period = 50, .work = 2, .deadline = 50},
        {.name = "display", .period = 200, .work = 30, .deadline = 200}
    };
    char picture[COUNT][SHOWN + 1] = {0};

    for (int now = 0; now < TIME; now++) {
        int running = -1;                               /* nobody */

        for (int i = 0; i < COUNT; i++) {
            if (now % tasks[i].period == 0) {
                tasks[i].due = now;
                tasks[i].left = tasks[i].work;
            }
            if (running == -1 && tasks[i].left > 0) {
                running = i;
            }
        }
        if (now < SHOWN) {
            for (int i = 0; i < COUNT; i++) {
                picture[i][now] = i == running ? '#' : '.';
            }
        }
        if (running >= 0) {
            struct task *t = &tasks[running];

            t->left--;                                  /* it runs for 1 ms */
            if (t->left == 0 && now + 1 - t->due > t->worst) {
                t->worst = now + 1 - t->due;
            }
        }
    }
    for (int i = 0; i < COUNT; i++) {
        printf("%-8s %s\n", tasks[i].name, picture[i]);
    }
    for (int i = 0; i < COUNT; i++) {
        printf("%s: worst %d ms, deadline %d ms %s\n", tasks[i].name, tasks[i].worst,
               tasks[i].deadline, tasks[i].worst <= tasks[i].deadline ? "ok" : "LATE");
    }
    return 0;
}
