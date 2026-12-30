#include <stdio.h>
#include "ring.h"

/* Always succeeds. If the ring is full, the oldest value is lost. */
static void ring_put_over(struct ring *r, int item)
{
    if (ring_count(r) == RING_SIZE) {
        r->out++;
    }
    ring_put(r, item);
}

int main(void)
{
    struct ring r = {.in = 0};
    int item = 0;

    for (int i = 1; i <= 20; i++) {
        ring_put_over(&r, i);
    }
    while (ring_take(&r, &item)) {
        printf("%d ", item);
    }
    printf("\n");
    return 0;
}
