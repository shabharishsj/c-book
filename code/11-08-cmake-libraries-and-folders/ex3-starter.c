#include <stdio.h>

#include "ex3-mean-starter.h"

/* No value above 100. */
int limit(int x)
{
    return x > 100 ? 100 : x;
}

int main(void)
{
    int list[] = {250, 42, 7, 93};

    for (int i = 0; i < 4; i++) {
        list[i] = limit(list[i]);
    }
    printf("mean %.1f\n", mean(list, 4));
    return 0;
}
