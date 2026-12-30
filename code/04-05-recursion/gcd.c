#include <assert.h>
#include <stdio.h>

int gcd(int a, int b)
{
    return b == 0 ? a : gcd(b, a % b);
}

int main(void)
{
    assert(gcd(12, 0) == 12);
    assert(gcd(7, 13) == 1);
    printf("%d\n", gcd(1071, 462));
    return 0;
}
