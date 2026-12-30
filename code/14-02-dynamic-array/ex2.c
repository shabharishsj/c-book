#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

struct array {
    int items[8];
    size_t count;
};

static bool pop(struct array *a, int *value)
{
    if (a->count == 0) {
        return false;
    }
    a->count--;
    *value = a->items[a->count];
    return true;
}

static bool fits(const struct array *a, size_t n)
{
    return n <= sizeof a->items / sizeof a->items[0] - a->count;
}

int main(void)
{
    struct array a = {.items = {5, 6, 7}, .count = 3};
    int value = 0;

    printf("%d %d %d\n", fits(&a, 5), fits(&a, 6), fits(&a, (size_t)-1));
    while (pop(&a, &value)) {
        printf("%d ", value);
    }
    printf("\n%d\n", fits(&a, 8));
    return 0;
}
