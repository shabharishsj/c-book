#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct player {
    char name[12];
    int points;
};

/* Highest points first, then by name. */
static int compare_players(const void *a, const void *b)
{
    const struct player *x = a;
    const struct player *y = b;

    if (x->points != y->points) {
        return x->points > y->points ? -1 : 1;
    }
    return strcmp(x->name, y->name);
}

int main(void)
{
    struct player list[] = {
        {"Mia", 120}, {"Tom", 95}, {"Ada", 120}, {"Zoe", 310}, {"Bob", 95}
    };
    size_t count = sizeof list / sizeof list[0];

    qsort(list, count, sizeof list[0], compare_players);
    for (size_t i = 0; i < count; i++) {
        printf("%-5s %4d\n", list[i].name, list[i].points);
    }
    return 0;
}
