#include <stdio.h>
#include <threads.h>
#include "spsc.h"

enum { LAST = 100000 };

static struct spsc queue;

static int producer(void *unused)
{
    (void)unused;
    for (int i = 1; i <= LAST; i++) {
        while (!spsc_put(&queue, i)) {
            thrd_yield();
        }
    }
    return 0;
}

int main(void)
{
    thrd_t helper;
    int expected = 1;
    int wrong = 0;

    if (thrd_create(&helper, producer, NULL) != thrd_success) {
        return 1;
    }
    while (expected <= LAST) {
        int item = 0;

        if (!spsc_take(&queue, &item)) {
            thrd_yield();
            continue;
        }
        if (item != expected) {
            wrong++;
        }
        expected++;
    }
    thrd_join(helper, NULL);
    printf("%d values, %d in the wrong order\n", expected - 1, wrong);
    return 0;
}
