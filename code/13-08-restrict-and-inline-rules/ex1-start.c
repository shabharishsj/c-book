#include <stdio.h>

static void add_all(int *total, const int *numbers, int n)
{
    for (int i = 0; i < n; i++) {
        *total += numbers[i];
    }
}

int main(void)
{
    int a[3] = {1, 2, 3};

    add_all(&a[2], a, 3);
    printf("%d\n", a[2]);
    return 0;
}
