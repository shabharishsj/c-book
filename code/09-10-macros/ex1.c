#include <stdio.h>

#define ADD(a, b) ((a) + (b))
#define NEGATE(x) (-(x))
#define LAST 5

int main(void)
{
    printf("%d\n", 2 * ADD(3, 4));
    printf("%d\n", NEGATE(LAST - 7));
#undef LAST
#define LAST 1
    printf("LAST %d\n", LAST);
    return 0;
}
