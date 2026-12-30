#include <stdio.h>

#ifndef GARDEN_VERSION
#define GARDEN_VERSION "unknown"
#endif

int main(void)
{
#ifdef NDEBUG
    printf("asserts are off\n");
#else
    printf("asserts are on\n");
#endif
    printf("version %s\n", GARDEN_VERSION);
    return 0;
}
