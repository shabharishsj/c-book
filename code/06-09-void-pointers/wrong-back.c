#include <stdbool.h>
#include <stdio.h>

bool is_above(int value, void *context)
{
    const int *limit = context;

    return value > *limit;
}

int main(void)
{
    double limit = 10.0;

    printf("%d\n", is_above(12, &limit));
    printf("%d\n", is_above(1, &limit));
    return 0;
}
