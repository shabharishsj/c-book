#include <stdio.h>

#define SQUARE(x) ((x) * (x))
#define TWICE(x) ((x) + (x))

int main(void)
{
    printf("%d %d\n", 16 / SQUARE(2), SQUARE(1 + 2));
    printf("%d\n", 10 * TWICE(3));
    return 0;
}
