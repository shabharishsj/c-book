#include <stdio.h>

int total(const int *first, const int *end)
{
    int sum = 0;

    for (const int *p = first; p < end; p++) {
        sum += *p;
    }
    return sum;
}

int main(void)
{
    int a[5] = {3, 1, 4, 1, 5};

    printf("%d\n", total(a, a + 5));
    printf("%d\n", total(a + 1, a + 3));
    printf("%d\n", total(a, a));
    return 0;
}
