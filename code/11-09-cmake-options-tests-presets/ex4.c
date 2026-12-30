#include <stdio.h>

#include "ex4-bar.h"

#ifndef BAR_WIDTH
#define BAR_WIDTH 20
#endif

int main(void)
{
    const int values[] = {0, 33, 100};
    char bar[BAR_WIDTH + 1] = "";

    for (int i = 0; i < 3; i++) {
        make_bar(bar, BAR_WIDTH, values[i]);
        printf("[%s]\n", bar);
    }
    return 0;
}
