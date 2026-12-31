#include <stdbool.h>
#include <stdio.h>

struct job {
    const char *name;
    int period;                         /* all times in milliseconds */
    int work;
    int deadline;
    int due;                            /* when it has to be done next */
    int worst;                          /* longest response time so far */
};

enum { COUNT = 3 };

int main(void)
{
    struct job jobs[COUNT] = {
        {.name = "valve", .period = 10, .work = 1, .deadline = 5},
        {.name = "buttons", .period = 50, .work = 2, .deadline = 50},
        {.name = "display", .period = 200, .work = 30, .deadline = 200}
    };
    int now = 0;

    while (now < 1000) {
        bool idle = true;

        for (int i = 0; i < COUNT; i++) {
            struct job *j = &jobs[i];

            if (now >= j->due) {
                now += j->work;                         /* do the job */
                if (now - j->due > j->worst) {
                    j->worst = now - j->due;
                }
                j->due += j->period;
                idle = false;
            }
        }
        if (idle) {
            now++;                                      /* nothing to do: wait */
        }
    }
    for (int i = 0; i < COUNT; i++) {
        printf("%s: worst %d ms, deadline %d ms %s\n", jobs[i].name, jobs[i].worst,
               jobs[i].deadline, jobs[i].worst <= jobs[i].deadline ? "ok" : "LATE");
    }
    return 0;
}
