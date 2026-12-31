#include <stdio.h>

struct interrupt {
    int number;
    int priority;
    int pending;
};

/* The place of the one that comes next, or -1. */
static int next(const struct interrupt *all, int count)
{
    int best = -1;

    for (int i = 0; i < count; i++) {
        if (all[i].pending && (best == -1 || all[i].priority < all[best].priority)) {
            best = i;
        }
    }
    return best;
}

int main(void)
{
    struct interrupt all[] = {{3, 128, 1}, {5, 0, 0}, {8, 64, 1}, {9, 64, 1}, {12, 192, 1}};
    int i = 0;

    while ((i = next(all, 5)) != -1) {
        printf("%d ", all[i].number);
        all[i].pending = 0;
    }
    printf("\n");
    return 0;
}
