#include <stdio.h>
#include <string.h>

struct game {
    int last_coins[4];          /* the last four coins */
    int lives;
    int points;
    int collected;
};

static void collect(struct game *g, int value)
{
    g->last_coins[g->collected] = value;
    g->collected++;
    g->points = value;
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
