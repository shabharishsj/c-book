#include <assert.h>
#include <stdio.h>

double magnitude(double x)
{
    return x < 0.0 ? -x : x;
}

double square_root(double number)
{
    double guess = number;

    assert(number > 0.0);
    while (magnitude(guess * guess - number) > number * 1e-12) {
        guess = (guess + number / guess) / 2.0;
    }
    return guess;
}

int main(void)
{
    double number = 0.0;

    assert(magnitude(square_root(9.0) - 3.0) < 1e-9);
    assert(magnitude(square_root(0.25) - 0.5) < 1e-9);

    printf("Number: ");
    if (scanf("%lf", &number) != 1 || !(number > 0.0 && number < 1e100)) {
        return 1;
    }
    printf("%.6f\n", square_root(number));
    return 0;
}
