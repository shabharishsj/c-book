#include <stdbool.h>
#include <stdio.h>

struct tank {
    int litres;
    int capacity;
};

static bool tank_fill(struct tank *t, int litres)
{
    if (litres < 0 || litres > t->capacity - t->litres) {
        return false;
    }
    t->litres += litres;
    return true;
}

static int tank_percent(const struct tank *t)
{
    return t->litres * 100 / t->capacity;
}

int main(void)
{
    struct tank t = {.litres = 10, .capacity = 50};

    if (!tank_fill(&t, 30)) {
        printf("too much\n");
    }
    printf("%d %%\n", tank_percent(&t));
    return 0;
}
