#include <stdio.h>

static void add(int *restrict out, const int *restrict a, const int *restrict b, int n)
{
    for (int i = 0; i < n; i++) {
        out[i] = a[i] + b[i];
    }
}

int main(void)
{
    int numbers[3] = {1, 2, 3};
    int doubled[3] = {0};

    add(doubled, numbers, numbers, 3);  /* allowed: numbers is only read */
    printf("%d %d %d\n", doubled[0], doubled[1], doubled[2]);
    return 0;
}
