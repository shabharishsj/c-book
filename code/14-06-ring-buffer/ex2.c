#include <stdbool.h>
#include <stdio.h>

enum { SIZE = 4 };

struct ring {
    int items[SIZE];
    unsigned int in;
    unsigned int out;
    unsigned int lost;
};

static bool ring_peek(const struct ring *r, unsigned int behind, int *item)
{
    if (behind >= r->in - r->out) {
        return false;
    }
    *item = r->items[(r->out + behind) % SIZE];
    return true;
}

static void ring_put_counted(struct ring *r, int item)
{
    if (r->in - r->out == SIZE) {
        r->lost++;
        return;
    }
    r->items[r->in % SIZE] = item;
    r->in++;
}

int main(void)
{
    struct ring r = {.in = 7, .out = 7};
    int item = 0;

    for (int i = 1; i <= 6; i++) {
        ring_put_counted(&r, i * i);
    }
    for (unsigned int i = 0; ring_peek(&r, i, &item); i++) {
        printf("%d ", item);
    }
    printf("lost: %u, in the ring: %u\n", r.lost, r.in - r.out);
    return 0;
}
