#include <stdio.h>

#ifndef SPEED
#define SPEED 3
#endif

#define DISTANCE (SPEED * 4)

int main(void)
{
    printf("%d metres\n", DISTANCE);
    return 0;
}
