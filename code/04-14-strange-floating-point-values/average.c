#include <assert.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>

bool is_plausible(double celsius)
{
    return celsius > -50.0 && celsius < 100.0;
}

int main(void)
{
    double total = 0.0;
    int count = 0;

    assert(!is_plausible(NAN));
    assert(!is_plausible(INFINITY));

    for (int i = 0; i < 4; i++) {
        double value = i == 2 ? NAN : 20.0 + i;

        if (is_plausible(value)) {
            total += value;
            count++;
        } else {
            printf("measurement %d is not usable\n", i);
        }
    }

    double average = count > 0 ? total / count : NAN;

    if (isfinite(average)) {
        printf("average: %.2f\n", average);
    } else {
        printf("no data\n");
    }
    return 0;
}
