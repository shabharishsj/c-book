#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

struct array {
    int items[8];
    size_t count;
};

static bool pop(struct array *a, int *value)
{
    /* your code here */
    (void)a;
    (void)value;
    return false;
}

static bool fits(const struct array *a, size_t n)
{
    /* your code here. Careful: n may be very large. */
    (void)a;
    (void)n;
    return false;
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
