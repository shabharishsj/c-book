#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <ucontext.h>

enum { MOST = 9, STACK = 64 * 1024 };

struct task {
    ucontext_t saved;
    char *stack;
    int number;
    int last;
    bool finished;
};

static struct task tasks[MOST];
static ucontext_t scheduler;
static int current;

static void yield(void)
{
    swapcontext(&tasks[current].saved, &scheduler);
}

static void count(void)
{
    struct task *t = &tasks[current];

    for (int i = 1; i <= t->last; i++) {
        printf("task %d: %d\n", t->number, i);
        yield();
    }
    printf("task %d ends\n", t->number);
    t->finished = true;
}

static bool prepare(struct task *t, int number, int last)
{
    t->stack = malloc(STACK);
    if (t->stack == NULL || getcontext(&t->saved) != 0) {
        return false;
    }
    t->number = number;
    t->last = last;
    t->saved.uc_stack.ss_sp = t->stack;
    t->saved.uc_stack.ss_size = STACK;
    t->saved.uc_link = &scheduler;              /* go there when the function ends */
    makecontext(&t->saved, count, 0);
    return true;
}

int main(int argc, char *argv[])
{
    int n = argc - 1;
    int left = n;

    if (n < 1 || n > MOST) {
        fprintf(stderr, "Usage: ex5 COUNT...\n");
        return 2;
    }
    for (int i = 0; i < n; i++) {
        char *end = NULL;
        long last = strtol(argv[i + 1], &end, 10);

        if (end == argv[i + 1] || *end != '\0' || last < 1 || last > 1000) {
            fprintf(stderr, "Usage: ex5 COUNT...\n");
            return 2;
        }
        if (!prepare(&tasks[i], i + 1, (int)last)) {
            fprintf(stderr, "no memory\n");
            return 1;
        }
    }
    while (left > 0) {
        for (current = 0; current < n; current++) {
            if (!tasks[current].finished) {
                swapcontext(&scheduler, &tasks[current].saved);
                left -= tasks[current].finished;
            }
        }
    }
    for (int i = 0; i < n; i++) {
        free(tasks[i].stack);
    }
    return 0;
}
