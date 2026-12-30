#include <stdio.h>
#include <stdlib.h>

enum { TASK_URGENT = 1u << 0, TASK_LATE = 1u << 1, TASK_DONE = 1u << 2 };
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
    struct task *t = malloc(sizeof *t);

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
        break;
    case UNIT_HOURS:
        printf("%s: %.1f hours", t->name, t->hours);
        break;
    }
    if (t->flags) {
        printf(",");
    }
    if (t->flags & TASK_URGENT) {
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
        .name = "form", .unit = UNIT_PAGES, .pages = 2, .flags = TASK_LATE});
    first = task_add(first, (struct task){
        .name = "report", .unit = UNIT_PAGES, .pages = 12,
        .flags = TASK_URGENT | TASK_LATE});
    first = task_add(first, (struct task){
        .name = "call", .unit = UNIT_HOURS, .hours = 0.5});

    for (struct task *t = first; t != NULL; t = t->next) {
        task_print(t);
        if (t->flags & TASK_URGENT) {
            urgent++;
        }
    }
    printf("urgent: %d\n", urgent);

    while (first != NULL) {
        struct task *next = first->next;

        free(first);
        first = next;
    }
    return 0;
}
