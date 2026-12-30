#include <stdio.h>
#include "list.h"

struct task {
    const char *name;
    int wakeups;
    struct link hook;           /* in the list ready or waiting */
};

static struct link ready;
static struct link waiting;

static void show(const char *title, const struct link *list)
{
    printf("%s:", title);
    for (const struct link *l = list->next; l != list; l = l->next) {
        const struct task *t = container_of(l, const struct task, hook);

        printf(" %s", t->name);
    }
    printf("\n");
}

/* Somebody has reported something for this task. */
static void wake_up(struct task *t)
{
    t->wakeups++;
    list_remove(&t->hook);
    list_push_back(&ready, &t->hook);
}

int main(void)
{
    struct task sensor = {.name = "sensor"};
    struct task pump = {.name = "pump"};
    struct task radio = {.name = "radio"};

    list_begin(&ready);
    list_begin(&waiting);
    list_push_back(&ready, &sensor.hook);
    list_push_back(&waiting, &pump.hook);
    list_push_back(&waiting, &radio.hook);
    show("ready  ", &ready);
    show("waiting", &waiting);

    wake_up(&radio);
    show("ready  ", &ready);
    show("waiting", &waiting);

    wake_up(&pump);
    printf("%s\n", list_is_empty(&waiting) ? "nobody waits" : "somebody waits");
    return 0;
}
