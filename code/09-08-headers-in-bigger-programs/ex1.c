#include <stdio.h>

static const int order[] = {
#include "b.inc.h"
#include "a.inc.h"
    3
};

int main(void)
{
    for (size_t i = 0; i < sizeof order / sizeof order[0]; i++) {
        printf("%d ", order[i]);
    }
    printf("\n");
    return 0;
}
