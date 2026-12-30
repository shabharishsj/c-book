#include <stdio.h>
#include <stdlib.h>

enum { TASK_URGENT = 1, TASK_LATE, TASK_DONE };
enum unit { UNIT_PAGES, UNIT_HOURS };

struct task {
    struct task *next;
    const char *name;
    unsigned int flags;
    enum unit unit;
    union {
        int pages;
        double hours;
    };
};

static struct task *task_add(struct task *first, struct task content)
{
    struct task *t = malloc(sizeof(t));

    if (t == NULL) {
        return first;
    }
    *t = content;
    t->next = first;
    return t;
}

static void task_print(const struct task *t)
{
    switch (t->unit) {
    case UNIT_PAGES:
        printf("%s: %d pages", t->name, t->pages);
    case UNIT_HOURS:
        printf("%s: %.1f hours", t->name, t->hours);
        break;
    }
    if (t->flags) {
        printf(",");
    }
    if (t->flags == TASK_URGENT) {
        printf(" urgent");
    }
    if (t->flags & TASK_LATE) {
        printf(" late");
    }
    printf("\n");
}

int main(void)
{
    struct task *first = NULL;
    int urgent = 0;

    first = task_add(first, (struct task){
        .name = "form", .pages = 2, .flags = TASK_LATE});
    first = task_add(first, (struct task){
        .name = "report", .pages = 12, .flags = TASK_URGENT | TASK_LATE});
    first = task_add(first, (struct task){
        .name = "call", .hours = 0.5});

    for (struct task *t = first; t != NULL; t = t->next) {
        task_print(t);
        if (t->flags & TASK_URGENT) {
            urgent++;
        }
    }
    printf("urgent: %d\n", urgent);

    for (struct task *t = first; t != NULL; t = t->next) {
        free(t);
    }
    return 0;
}
