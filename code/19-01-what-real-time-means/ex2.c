#include <stdbool.h>
#include <stdio.h>

struct task {
    const char *name;
    int priority;                       /* here, a larger number is more important */
    bool ready;
};

static int choose(const struct task tasks[], int count)
{
    int best = -1;

    for (int i = 0; i < count; i++) {
        if (tasks[i].ready && (best == -1 || tasks[i].priority > tasks[best].priority)) {
            best = i;
        }
    }
    return best;
}

int main(void)
{
    struct task tasks[] = {
        {"display", 1, true}, {"valve", 9, true}, {"log", 1, true}, {"buttons", 5, true}
    };
    int running = choose(tasks, 4);

    while (running >= 0) {
        printf("%s\n", tasks[running].name);
        tasks[running].ready = false;           /* it has finished */
        running = choose(tasks, 4);
    }
    printf("nobody\n");
    return 0;
}
