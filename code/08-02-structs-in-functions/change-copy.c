#include <stdio.h>

struct player {
    const char *name;
    int points;
};

int main(void)
{
    struct player players[] = {{"Ada", 5}, {"Bob", 7}};

    for (int i = 0; i < 2; i++) {
        struct player p = players[i];

        p.points += 10;
    }
    printf("%d %d\n", players[0].points, players[1].points);
    return 0;
}
