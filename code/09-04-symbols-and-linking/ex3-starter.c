#include <stdio.h>
#include "ex3-score-starter.h"

static void show(const char *name, int player)
{
    printf("%s %d\n", name, score_get(player));
}

int main(void)
{
    score_add(0, 2);
    score_add(1, 1);
    score_add(0, 1);
    show("Ada", 0);
    show("Bob", 1);
    return 0;
}
