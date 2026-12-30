#include <limits.h>
#include <stdio.h>

/* The number without its minus sign: 5 for -5, and 5 for 5 */
int absolute(int n)
{
    return n < 0 ? -n : n;
}

int main(void)
{
    printf("%d\n", absolute(-5));
    printf("%d\n", absolute(INT_MIN));
    return 0;
}
