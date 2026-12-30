#include <stdio.h>

void mystery(int a[], int n, int x)
{
    for (int i = 0; i < n; i++) {
        a[i] += x;
    }
    x = 100;
}

int main(void)
{
    int a[4] = {1, 2, 3, 4};
    int x = 10;

    mystery(a, 3, x);
    printf("%d %d %d %d, %d\n", a[0], a[1], a[2], a[3], x);
    return 0;
}
