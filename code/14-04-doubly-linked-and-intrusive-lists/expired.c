#include <stdio.h>
#include <stdlib.h>
#include "list.h"

struct timer {
    int seconds_left;
    struct link hook;
};

/* One second passes. Timers that have run out are removed and freed. */
static int tick(struct link *timers)
{
    int expired = 0;

    for (struct link *l = timers->next, *next; l != timers; l = next) {
        struct timer *t = container_of(l, struct timer, hook);

        next = l->next;
        t->seconds_left--;
        if (t->seconds_left <= 0) {
            list_remove(l);
            free(t);
            expired++;
        }
    }
    return expired;
}

int main(void)
{
    const int seconds[] = {2, 1, 3, 2};
    struct link timers;

    list_begin(&timers);
    for (int i = 0; i < 4; i++) {
        struct timer *t = malloc(sizeof *t);

        if (t == NULL) {
            break;                      /* the loop below frees the others */
        }
        t->seconds_left = seconds[i];
        list_push_back(&timers, &t->hook);
    }
    for (int second = 1; !list_is_empty(&timers); second++) {
        printf("second %d: %d expired\n", second, tick(&timers));
    }
    return 0;
}
