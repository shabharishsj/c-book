#include <math.h>
#include <stdio.h>

int main(void)
{
    double largest = NAN;

    for (int i = 1; i <= 5; i++) {
        double value = i * 1.5;

        if (value > largest) {
            largest = value;
        }
    }
    printf("found: %d\n", isfinite(largest) != 0);
    return 0;
}
