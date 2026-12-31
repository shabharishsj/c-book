#include <stdbool.h>
#include <stdio.h>

enum { MOST = 20, NAME = 16 };

struct interrupt {
    char name[NAME];
    int priority;
    int time;
    int left;                                   /* steps to do */
    bool begun;
};

static bool parse(const char *line, struct interrupt *n)
{
    char rest[2] = "";

    *n = (struct interrupt){0};
    return sscanf(line, "%15s %d %d %d %1s", n->name, &n->priority, &n->time, &n->left, rest) == 4
           && n->priority >= 0 && n->priority <= 255 && n->time >= 0 && n->time <= 1000
           && n->left >= 1 && n->left <= 1000;
}

/* The place of the best one that is waiting, or -1. */
static int best_waiting(const struct interrupt *all, int count, int now)
{
    int best = -1;

    for (int i = 0; i < count; i++) {
        if (!all[i].begun && all[i].time <= now
            && (best == -1 || all[i].priority < all[best].priority)) {
            best = i;
        }
    }
    return best;
}

int main(void)
{
    struct interrupt all[MOST];
    int stack[MOST];                            /* the top one is running */
    int depth = 0;
    int deepest = 0;
    int count = 0;
    int finished = 0;
    char line[100];

    while (fgets(line, sizeof line, stdin) != NULL) {
        if (count == MOST || !parse(line, &all[count])) {
            fprintf(stderr, "line %d: wrong\n", count + 1);
            return 2;
        }
        count++;
    }
    for (int now = 0; finished < count; now++) {
        bool ended = false;
        int waiting = 0;

        if (depth > 0 && all[stack[depth - 1]].left == 0) {
            printf("%d: %s ends\n", now, all[stack[depth - 1]].name);
            depth--;
            finished++;
            ended = true;
        }
        waiting = best_waiting(all, count, now);
        if (waiting != -1
            && (depth == 0 || all[waiting].priority < all[stack[depth - 1]].priority)) {
            if (depth > 0 && !ended) {
                printf("%d: %s interrupted by %s\n", now, all[stack[depth - 1]].name,
                       all[waiting].name);
            }
            printf("%d: %s begins\n", now, all[waiting].name);
            all[waiting].begun = true;
            stack[depth] = waiting;
            depth++;
            deepest = depth > deepest ? depth : deepest;
        } else if (ended && depth > 0) {
            printf("%d: %s goes on\n", now, all[stack[depth - 1]].name);
        }
        if (depth > 0) {
            all[stack[depth - 1]].left--;
        }
    }
    printf("deepest %d\n", deepest);
    return 0;
}
