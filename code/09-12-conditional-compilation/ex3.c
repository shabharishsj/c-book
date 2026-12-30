#include <stdio.h>

#ifndef DEBUG
#define DEBUG 0
#endif

enum { RETRIES = 3 };

int main(void)
{
#if DEBUG
    printf("debug, ");
#else
    printf("release, ");
#endif

#if __SIZEOF_POINTER__ == 8
    printf("64 bits, ");
#else
    printf("32 bits, ");
#endif

    if (RETRIES > 0) {
        printf("%d retries\n", RETRIES);
    } else {
        printf("no retries\n");
    }
    return 0;
}
