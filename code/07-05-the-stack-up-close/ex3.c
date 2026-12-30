#include <stdio.h>

int digit_sum(int n)
{
    return n == 0 ? 0 : n % 10 + digit_sum(n / 10);
}

long digit_sum_to(int n)
{
    long sum = 0;

    for (int i = 1; i <= n; i++) {
        sum += digit_sum(i);
    }
    return sum;
}

int main(void)
{
    printf("%ld\n", digit_sum_to(10));
    printf("%ld\n", digit_sum_to(3000000));
    return 0;
}
