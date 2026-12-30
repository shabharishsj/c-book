#include <limits.h>
#include <stdbool.h>
#include <stdio.h>

/* Can a and b be added without an overflow? Both must be 0 or larger. */
bool can_add(int a, int b)
{
    return a <= INT_MAX - b;
}

int main(void)
{
    printf("%d\n", can_add(2000000000, 100000000));
    printf("%d\n", can_add(2000000000, 200000000));
    return 0;
}
