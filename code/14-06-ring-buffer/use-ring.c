#include <limits.h>
#include <stdio.h>
#include "ring.h"

int main(void)
{
    /* The counters begin shortly before their largest value. */
    struct ring r = {.in = UINT_MAX - 5, .out = UINT_MAX - 5};
    int item = 0;
    int refused = 0;

    for (int i = 1; i <= 10; i++) {
        if (!ring_put(&r, i)) {
            refused++;
        }
    }
    printf("in = %u, out = %u, %u in the ring, %d refused\n",
           r.in, r.out, ring_count(&r), refused);
    while (ring_take(&r, &item)) {
        printf("%d ", item);
    }
    printf("\n");
    return 0;
}
