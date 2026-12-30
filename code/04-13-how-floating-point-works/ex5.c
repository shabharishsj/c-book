#include <stdio.h>

enum { TRADES = 100 * 2800 };

const double factor = 1.00001;

double trade(double index, int number)
{
    return number % 2 == 0 ? index * factor : index / factor;
}

double cut3(double x)
{
    return (double)(long long)(x * 1000.0) / 1000.0;
}

double round3(double x)
{
    return (double)(long long)(x * 1000.0 + 0.5) / 1000.0;
}

int main(void)
{
    double normal = 1000.0;
    double cut = 1000.0;
    double rounded = 1000.0;

    for (int i = 0; i < TRADES; i++) {
        normal = trade(normal, i);
        cut = cut3(trade(cut, i));
        rounded = round3(trade(rounded, i));
    }

    printf("normal:  %.3f\n", normal);
    printf("cut:     %.3f\n", cut);
    printf("rounded: %.3f\n", rounded);
    return 0;
}
