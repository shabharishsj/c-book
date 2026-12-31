#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct task {
    char name[12];
    int period;
    int deadline;
};

static int compare(const void *a, const void *b)
{
    const struct task *x = a;
    const struct task *y = b;

    if (x->deadline != y->deadline) {
        return x->deadline < y->deadline ? -1 : 1;
    }
    return strcmp(x->name, y->name);
}

int main(void)
{
    struct task tasks[] = {
        {"display", 200, 200}, {"valve", 10, 5}, {"radio", 50, 50}, {"alarm", 1000, 3},
        {"buttons", 50, 50}
    };

    qsort(tasks, 5, sizeof tasks[0], compare);
    for (int i = 0; i < 5; i++) {
        printf("priority %d: %s (%d ms)\n", 5 - i, tasks[i].name, tasks[i].deadline);
    }
    return 0;
}
