#include <stdio.h>

int sum_up_to(int n)
{
    if (n == 0) {
        return 0;
    }
    return n + sum_up_to(n - 1);
}

int main(void)
{
    printf("%d\n", sum_up_to(4));
    return 0;
}
