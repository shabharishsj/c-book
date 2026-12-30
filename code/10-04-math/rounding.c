#include <math.h>
#include <stdio.h>

int main(void)
{
    const double values[] = {2.4, 2.5, 2.6, 3.5, -2.4, -2.5, -2.6};

    printf("%6s %6s %6s %6s %6s %10s\n",
           "value", "floor", "ceil", "trunc", "round", "nearbyint");
    for (size_t i = 0; i < sizeof values / sizeof values[0]; i++) {
        double x = values[i];

        printf("%6.1f %6.1f %6.1f %6.1f %6.1f %10.1f\n",
               x, floor(x), ceil(x), trunc(x), round(x), nearbyint(x));
    }
    return 0;
}
