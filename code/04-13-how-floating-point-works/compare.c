#include <stdbool.h>
#include <stdio.h>

double distance(double a, double b)
{
    return a > b ? a - b : b - a;
}

bool nearly_equal(double a, double b, double tolerance)
{
    return distance(a, b) <= tolerance;
}

int main(void)
{
    double sum = 0.1 + 0.2;

    printf("%d\n", sum == 0.3);
    printf("%d\n", nearly_equal(sum, 0.3, 0.000001));
    return 0;
}
