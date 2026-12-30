#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct city {
    const char *name;
    int people;             /* thousands */
};

static int by_name(const void *a, const void *b)
{
    const struct city *const *x = a;
    const struct city *const *y = b;

    return strcmp((*x)->name, (*y)->name);
}

static int by_people(const void *a, const void *b)
{
    const struct city *const *x = a;
    const struct city *const *y = b;

    return ((*x)->people > (*y)->people) - ((*x)->people < (*y)->people);
}

int main(void)
{
    static const struct city cities[] = {
        {"Vienna", 2006}, {"Graz", 303}, {"Linz", 213}
    };
    const struct city *name_order[3] = {NULL};
    const struct city *size_order[3] = {NULL};

    for (int i = 0; i < 3; i++) {
        name_order[i] = &cities[i];
        size_order[i] = &cities[i];
    }
    qsort(name_order, 3, sizeof name_order[0], by_name);
    qsort(size_order, 3, sizeof size_order[0], by_people);
    for (int i = 0; i < 3; i++) {
        printf("%-7s %-7s\n", name_order[i]->name, size_order[i]->name);
    }
    return 0;
}
