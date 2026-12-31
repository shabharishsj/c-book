#include <stdio.h>

struct task {
    const char *name;
    int priority;
};

enum { COUNT = 4 };

static const struct task tasks[COUNT] = {
    {"idle", 0}, {"net", 2}, {"log", 1}, {"disk", 2}
};

static int choose(int current)
{
    int best = 0;

    for (int i = 1; i <= COUNT; i++) {
        int k = (current + i) % COUNT;

        if (tasks[k].priority > tasks[best].priority) {
            best = k;
        }
    }
    return best;
}

int main(void)
{
    int current = 0;

    for (int tick = 0; tick < 5; tick++) {
        current = choose(current);
        printf("%s\n", tasks[current].name);
    }
    return 0;
}
