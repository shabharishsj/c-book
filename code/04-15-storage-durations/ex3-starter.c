#include <stdio.h>

double add_and_average(double value)
{
    static double total;
    int count = 0;

    total = 0.0;
    total += value;
    count++;
    return total / count;
}

int main(void)
{
    printf("%.1f\n", add_and_average(20.0));
    printf("%.1f\n", add_and_average(22.0));
    printf("%.1f\n", add_and_average(24.0));
    return 0;
}
