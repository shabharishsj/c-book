#include <stdio.h>

int digit_sum(int n)
{
    return n == 0 ? 0 : n % 10 + digit_sum(n / 10);
}

long digit_sum_to(int n)
{
    char note[64];

    snprintf(note, sizeof note, "at %d", n);
    if (n == 0) {
        return 0;
    }
    /* the last part is always 0. It only makes sure that note is used. */
    return digit_sum(n) + digit_sum_to(n - 1) + (note[0] == 'x');
}

int main(void)
{
    printf("%ld\n", digit_sum_to(10));
    printf("%ld\n", digit_sum_to(3000000));
    return 0;
}
