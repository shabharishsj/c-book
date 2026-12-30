#include <stdio.h>

void down(int n)
{
    if (n == 0) {
        return;
    }
    printf("%d ", n);
    down(n - 1);
}

void up(int n)
{
    if (n == 0) {
        return;
    }
    up(n - 1);
    printf("%d ", n);
}

int main(void)
{
    down(5);
    printf("\n");
    up(5);
    printf("\n");
    return 0;
}
