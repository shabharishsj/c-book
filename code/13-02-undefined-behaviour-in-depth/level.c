#include <limits.h>
#include <stdio.h>

static int is_last(int number)
{
    int next = number + 1;

    return next < number;
}

int main(void)
{
    volatile int number = INT_MAX;

    printf("%d\n", is_last(number));
    return 0;
}
