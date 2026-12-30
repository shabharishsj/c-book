#include <stdio.h>

int sum_up_to(int n)
{
    return n + sum_up_to(n - 1);
}

int main(void)
{
    printf("%d\n", sum_up_to(4));
    return 0;
}
