#include <stdio.h>
#include <string.h>
#include "list.h"

enum { LEVELS = 3, TASKS = 8 };

struct task {
    char name[11];
    int level;
    int sleep_left;
    struct link hook;           /* in ready[level] or in sleeping */
};

static struct link ready[LEVELS];
static struct link sleeping;

static void make_ready(struct task *t)
{
    list_remove(&t->hook);
    list_push_back(&ready[t->level], &t->hook);
}

static void run(void)
{
    for (struct link *l = sleeping.next, *next; l != &sleeping; l = next) {
        struct task *t = container_of(l, struct task, hook);

        next = l->next;
        t->sleep_left--;
        if (t->sleep_left == 0) {
            make_ready(t);
        }
    }
    for (int level = 0; level < LEVELS; level++) {
        if (!list_is_empty(&ready[level])) {
            struct task *t = container_of(ready[level].next, struct task, hook);

            printf("%s\n", t->name);
            make_ready(t);
            return;
        }
    }
    printf("idle\n");
}

int main(void)
{
    static struct task tasks[TASKS];
    int count = 0;
    char line[80] = "";

    list_begin(&sleeping);
    for (int level = 0; level < LEVELS; level++) {
        list_begin(&ready[level]);
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        char name[11] = "";
        int number = 0;

        if (sscanf(line, "new %10s %d", name, &number) == 2) {
            if (count < TASKS && number >= 0 && number < LEVELS) {
                struct task *t = &tasks[count];

                strcpy(t->name, name);
                t->level = number;
                list_begin(&t->hook);
                make_ready(t);
                count++;
            }
        } else if (sscanf(line, "sleep %10s %d", name, &number) == 2) {
            for (int i = 0; i < count; i++) {
                if (strcmp(tasks[i].name, name) == 0 && number > 0) {
                    tasks[i].sleep_left = number;
                    list_remove(&tasks[i].hook);
                    list_push_back(&sleeping, &tasks[i].hook);
                }
            }
        } else if (strncmp(line, "run", 3) == 0) {
            run();
        }
    }
    return 0;
}
