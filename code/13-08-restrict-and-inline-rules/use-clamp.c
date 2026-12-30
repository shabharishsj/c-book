#include <stdio.h>

#include "clamp.h"

int main(void)
{
    int (*function)(int, int, int) = clamp;     /* for this, one needs a real one */

    printf("%d %d\n", clamp(99, 0, 50), function(-5, 0, 50));
    return 0;
}
