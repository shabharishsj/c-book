#include <stdio.h>

#include "ex4-clamp.h"

int main(void)
{
    printf("%d %d %d\n", clamp(-5, 0, 100), clamp(50, 0, 100),
           clamp(500, 0, 100));
    return 0;
}
