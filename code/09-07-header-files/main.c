#include <stdio.h>
#include "tank.h"

int main(void)
{
    struct tank t = {.litres = 10, .capacity = 50};

    if (!tank_fill(&t, 30)) {
        printf("too much\n");
    }
    printf("%d %%\n", tank_percent(&t));
    return 0;
}
