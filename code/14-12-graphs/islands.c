#include <stdbool.h>
#include <stdio.h>

enum { PEOPLE = 8 };

/* Who knows whom? The lists end with -1. */
static const int friends[PEOPLE][4] = {
    {1, 2, -1}, {0, 2, -1}, {0, 1, -1}, {4, -1},
    {3, 5, -1}, {4, -1},    {-1},       {-1},
};

static int group[PEOPLE];               /* 0: not visited yet */

static void visit(int person, int number)
{
    if (group[person] != 0) {
        return;
    }
    group[person] = number;
    for (int i = 0; friends[person][i] >= 0; i++) {
        visit(friends[person][i], number);
    }
}

int main(void)
{
    int groups = 0;

    for (int p = 0; p < PEOPLE; p++) {
        if (group[p] == 0) {
            groups++;
            visit(p, groups);
        }
    }
    for (int p = 0; p < PEOPLE; p++) {
        printf("%d ", group[p]);
    }
    printf("-> %d groups\n", groups);
    return 0;
}
