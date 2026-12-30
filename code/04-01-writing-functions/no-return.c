#include <stdio.h>

int sum_up_to(int n)
{
    int total = 0;

    for (int i = 1; i <= n; i++) {
        total += i;
    }
}

int main(void)
{
    printf("%d\n", sum_up_to(10));
    return 0;
}
