#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

enum { MOST = 10 };

struct task {
    char letter;
    int priority;
    int run;
    int sleep;
    int left;
    int wake;                           /* from this tick on, it may run */
};

static bool parse(const char *line, struct task *t)
{
    char rest[2] = "";

    if (sscanf(line, " %c %d %d %d %1s", &t->letter, &t->priority, &t->run, &t->sleep, rest) != 4) {
        return false;
    }
    t->left = t->run;
    t->wake = 0;
    return t->priority >= 1 && t->priority <= 100 && t->run >= 1 && t->run <= 1000
           && t->sleep >= 0 && t->sleep <= 1000;
}

/* The index of the task that runs in this tick, or -1. */
static int choose(const struct task tasks[], int count, int last, int now)
{
    int best = -1;

    for (int i = 1; i <= count; i++) {
        int k = (last + i) % count;

        if (tasks[k].wake <= now && (best < 0 || tasks[k].priority > tasks[best].priority)) {
            best = k;
        }
    }
    return best;
}

int main(int argc, char *argv[])
{
    struct task tasks[MOST];
    char line[100];
    char *end = NULL;
    long ticks = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    int count = 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || ticks < 1 || ticks > 200) {
        fprintf(stderr, "Usage: ex4 TICKS\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        if (count == MOST || !parse(line, &tasks[count])) {
            fprintf(stderr, "line %d: wrong\n", count + 1);
            return 2;
        }
        count++;
    }

    int last = count - 1;                       /* so the search begins with 0 */

    for (int now = 0; now < ticks; now++) {
        int k = choose(tasks, count, last, now);

        if (k < 0) {
            putchar('-');
            continue;
        }
        putchar(tasks[k].letter);
        last = k;
        tasks[k].left--;
        if (tasks[k].left == 0) {
            tasks[k].left = tasks[k].run;
            tasks[k].wake = now + 1 + tasks[k].sleep;
        }
    }
    putchar('\n');
    return 0;
}
