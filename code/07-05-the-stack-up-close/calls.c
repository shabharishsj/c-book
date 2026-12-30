#include <stdio.h>

int square(int x)
{
    int result = x * x;
    return result;
}

int sum_of_squares(int a, int b)
{
    int sum = square(a);
    sum += square(b);
    return sum;
}

int main(void)
{
    printf("%d\n", sum_of_squares(3, 4));
    return 0;
}
