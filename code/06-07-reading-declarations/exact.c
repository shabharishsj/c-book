#include <stdio.h>

double length_squared(const double (*v)[3])
{
    double total = 0.0;

    for (size_t i = 0; i < sizeof *v / sizeof (*v)[0]; i++) {
        total += (*v)[i] * (*v)[i];
    }
    return total;
}

int main(void)
{
    const double point[3] = {1.0, 2.0, 2.0};

    printf("%.1f\n", length_squared(&point));
    return 0;
}
