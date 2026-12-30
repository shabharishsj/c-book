#include <stdio.h>

static void add_all(int *total, const int *numbers, int n)
{
    int sum = 0;

    for (int i = 0; i < n; i++) {
        sum += numbers[i];
    }
    *total += sum;
}

int main(void)
{
    int a[3] = {1, 2, 3};

    add_all(&a[2], a, 3);
    printf("%d\n", a[2]);
    return 0;
}
