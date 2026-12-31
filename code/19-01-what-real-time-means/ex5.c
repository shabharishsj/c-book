#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

enum { MOST = 10, LONGEST = 1000 };

struct task {
    char name[9];
    int period;
    int work;
    int deadline;
    int due;
    int left;
    int worst;
    int late;
    char picture[LONGEST + 1];
};

static struct task tasks[MOST];

static bool parse(const char *line, struct task *t)
{
    char name[10] = "";
    char rest[2] = "";

    if (sscanf(line, "%9s %d %d %d %1s", name, &t->period, &t->work, &t->deadline, rest) != 4
        || name[8] != '\0') {
        return false;
    }
    snprintf(t->name, sizeof t->name, "%.8s", name);
    return t->period >= 1 && t->period <= LONGEST && t->work >= 1 && t->work <= t->period
           && t->deadline >= 1 && t->deadline <= t->period;
}

/* One millisecond. */
static void step(int count, int now)
{
    struct task *running = NULL;

    for (int i = 0; i < count; i++) {
        struct task *t = &tasks[i];

        if (now % t->period == 0) {
            t->late += t->left > 0;             /* the old job is not finished */
            t->left = t->work;
            t->due = now;
        }
        if (running == NULL && t->left > 0) {
            running = t;
        }
        t->picture[now] = running == t ? '#' : '.';
    }
    if (running != NULL) {
        running->left--;
        if (running->left == 0) {
            int response = now + 1 - running->due;

            running->worst = response > running->worst ? response : running->worst;
            running->late += response > running->deadline;
        }
    }
}

int main(int argc, char *argv[])
{
    char line[200];
    char *end = NULL;
    long time = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    int count = 0;
    int late = 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || time < 1 || time > LONGEST) {
        fprintf(stderr, "Usage: ex5 TIME\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        if (count == MOST || !parse(line, &tasks[count])) {
            fprintf(stderr, "line %d: wrong\n", count + 1);
            return 2;
        }
        count++;
    }
    if (count == 0) {
        fprintf(stderr, "no tasks\n");
        return 2;
    }
    for (int now = 0; now < time; now++) {
        step(count, now);
    }
    for (int i = 0; i < count; i++) {
        printf("%-8s %s\n", tasks[i].name, tasks[i].picture);
    }
    for (int i = 0; i < count; i++) {
        printf("%s: worst %d of %d, late %d\n", tasks[i].name, tasks[i].worst, tasks[i].deadline,
               tasks[i].late);
        late += tasks[i].late;
    }
    return late > 0;
}
