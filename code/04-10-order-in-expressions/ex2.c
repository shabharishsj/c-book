#include <stdio.h>

int next_sum(int n)
{
    return 2 * n + (n + 1);
}

int main(void)
{
    printf("%d %d %d\n", next_sum(5), next_sum(0), next_sum(-3));
    return 0;
}
