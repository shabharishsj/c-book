#include <stdio.h>

int main(void)
{
    int days = 30;
    long long a = 30LL * 24 * 60 * 60 * 1000;
    long long b = (long long)days * 24 * 60 * 60 * 1000;

    printf("%lld %lld\n", a, b);
    return 0;
}
