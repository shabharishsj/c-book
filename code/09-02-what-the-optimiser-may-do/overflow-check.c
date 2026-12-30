#include <limits.h>
#include <stdio.h>

static int add_hundred(int x)
{
    int sum = x + 100;

    if (sum < x) {
        printf("overflow! ");
        return INT_MAX;
    }
    return sum;
}

int main(void)
{
    int near_the_end = INT_MAX - 5;

    printf("%d\n", add_hundred(near_the_end));
    return 0;
}
