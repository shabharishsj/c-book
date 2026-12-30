#include <stdio.h>

#ifndef SPEED
#define SPEED 3
#endif

#ifndef SECONDS
#define SECONDS 10
#endif

#if SPEED < 1
#error "SPEED must be at least 1"
#endif

#define DISTANCE (SPEED * SECONDS)

int main(void)
{
    printf("%d metres per second for %d seconds: %d metres\n",
           SPEED, SECONDS, DISTANCE);
    return 0;
}
