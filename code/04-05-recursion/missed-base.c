#include <stdio.h>

int count_pairs(int n)
{
    if (n == 0) {
        return 0;
    }
    return 1 + count_pairs(n - 2);
}

int main(void)
{
    printf("%d\n", count_pairs(10));
    printf("%d\n", count_pairs(7));
    return 0;
}
