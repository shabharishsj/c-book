#include <stdio.h>

#include "length.h"

int main(void)
{
    struct message m = {0, 7};

    printf("returned %d, ", lengthen((struct header *)&m, &m));
    printf("stored %d\n", m.length);
    return 0;
}
