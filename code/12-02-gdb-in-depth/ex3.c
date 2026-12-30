#include <stdio.h>

#define LAST 4

struct game {
    int last_coins[LAST];       /* the last four coins */
    int lives;
    int points;
    int collected;
};

static void collect(struct game *g, int value)
{
    g->last_coins[g->collected % LAST] = value;
    g->collected++;
    g->points += value;
}

int main(void)
{
    struct game g = {.lives = 3};

    for (int i = 0; i < 5; i++) {
        collect(&g, 10);
    }
    printf("%d lives, %d points\n", g.lives, g.points);
    return 0;
}
