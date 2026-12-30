#include <assert.h>
#include <stdio.h>

typedef double (*Function)(double);

double find_zero(Function f, double low, double high)
{
    assert(f(low) * f(high) <= 0.0);

    for (int i = 0; i < 50; i++) {
        double middle = (low + high) / 2.0;

        if (f(low) * f(middle) <= 0.0) {
            high = middle;
        } else {
            low = middle;
        }
    }
    return (low + high) / 2.0;
}

double square_minus_two(double x)
{
    return x * x - 2.0;
}

double cubic(double x)
{
    return x * x * x - x - 1.0;
}

int main(void)
{
    printf("%.6f\n", find_zero(square_minus_two, 0.0, 2.0));
    printf("%.6f\n", find_zero(cubic, 1.0, 2.0));
    return 0;
}
