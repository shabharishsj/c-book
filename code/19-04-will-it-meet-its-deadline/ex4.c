#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

enum { MOST = 30, LARGEST = 1000000 };

struct task {
    char name[17];
    long period;
    long work;
    long deadline;
};

static bool in_range(long n, long most)
{
    return n >= 1 && n <= most;
}

static bool parse(const char *line, struct task *t)
{
    char rest[2] = "";

    return sscanf(line, "%16s %ld %ld %ld %1s", t->name, &t->period, &t->work, &t->deadline, rest) == 4
           && t->name[15] == '\0' && in_range(t->period, LARGEST) && in_range(t->work, t->period)
           && in_range(t->deadline, t->period);
}

/* -1 if the deadline is missed. */
static long response_of(const struct task tasks[], int i, long lock)
{
    long r = tasks[i].work + lock;

    for (;;) {
        long next = tasks[i].work + lock;

        for (int k = 0; k < i; k++) {
            next += (r + tasks[k].period - 1) / tasks[k].period * tasks[k].work;
        }
        if (next > tasks[i].deadline) {
            return -1;
        }
        if (next == r) {
            return r;
        }
        r = next;
    }
}

int main(int argc, char *argv[])
{
    struct task tasks[MOST] = {0};
    char line[200];
    char *end = NULL;
    long lock = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    int count = 0;
    bool ok = true;
    double load = 0;

    if (argc > 2 || (argc == 2 && (end == argv[1] || *end != '\0' || lock < 0 || lock > LARGEST))) {
        fprintf(stderr, "Usage: ex4 [LOCK]\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        if (count == MOST || !parse(line, &tasks[count])) {
            fprintf(stderr, "line %d: wrong\n", count + 1);
            return 2;
        }
        count++;
    }
    for (int i = 0; i < count; i++) {
        long r = response_of(tasks, i, lock);

        load += (double)tasks[i].work / (double)tasks[i].period;
        if (r < 0) {
            printf("%s: LATE\n", tasks[i].name);
            ok = false;
        } else {
            printf("%s: %ld of %ld ok\n", tasks[i].name, r, tasks[i].deadline);
        }
    }
    printf("load %.0f%%\n", 100 * load);
    return ok ? 0 : 1;
}
