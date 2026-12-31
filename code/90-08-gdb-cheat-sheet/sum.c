#include <stdio.h>

static int sum_of(const int *values, int count)
{
    int sum = 0;

    for (int i = 1; i < count; i++) {
        sum += values[i];
    }
    return sum;
}

int main(void)
{
    int values[] = {10, 20, 30};

    printf("%d\n", sum_of(values, 3));
    return 0;
}
