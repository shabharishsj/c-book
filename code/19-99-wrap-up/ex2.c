#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MOST = 20, LARGEST = 1000000 };

struct task {
    char name[17];
    long period;
    long work;
    long deadline;
    long words;
    long left;
};

static bool in_range(long n, long least, long most)
{
    return n >= least && n <= most;
}

static bool parse(const char *line, struct task *t)
{
    char rest[2] = "";

    return sscanf(line, "%16s %ld %ld %ld %ld %ld %1s", t->name, &t->period, &t->work,
                  &t->deadline, &t->words, &t->left, rest) == 6
           && strlen(t->name) <= 15 && in_range(t->period, 1, LARGEST)
           && in_range(t->work, 1, t->period) && in_range(t->deadline, 1, t->period)
           && in_range(t->words, 1, 100000) && in_range(t->left, 0, t->words);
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
    long lock = argc == 2 ? strtol(argv[1], &end, 10) : -1;
    int count = 0;
    long bytes = 0;
    bool ready = true;

    if (argc != 2 || end == argv[1] || *end != '\0' || !in_range(lock, 0, LARGEST)) {
        fprintf(stderr, "Usage: ex2 LOCK\n");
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
        const struct task *t = &tasks[i];
        long r = response_of(tasks, i, i < count - 1 ? lock : 0);
        long needed = t->words - t->left + 16;

        if (r < 0) {
            printf("%s: LATE", t->name);
        } else {
            printf("%s: %ld of %ld us", t->name, r, t->deadline);
        }
        if (needed > t->words) {
            printf(", stack TOO SMALL\n");
        } else {
            printf(", stack %ld of %ld words\n", needed, t->words);
        }
        ready = ready && r >= 0 && needed <= t->words;
        bytes += 4 * t->words;
    }
    printf("%ld bytes of stacks, %s\n", bytes, ready ? "ready" : "NOT READY");
    return ready ? 0 : 1;
}
