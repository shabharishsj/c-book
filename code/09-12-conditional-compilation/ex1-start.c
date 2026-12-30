#include <stdio.h>

#define LEVEL 2
#define COLOUR 0

int main(void)
{
#ifdef COLOUR
    printf("A");
#endif
#if COLOUR
    printf("B");
#endif
#if LEVEL > 1 && defined(LEVEL)
    printf("C");
#elif LEVEL == 2
    printf("D");
#else
    printf("E");
#endif
#if UNKNOWN == 0
    printf("F");
#endif
    printf("\n");
    return 0;
}
