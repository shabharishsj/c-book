#include <float.h>
#include <math.h>
#include <stdio.h>

double measure(int i)
{
    switch (i) {
    case 0:
        return 12.5;
    case 1:
        return NAN;
    case 2:
        return 30.0;
    default:
        return 18.0;
    }
}

int main(void)
{
    double highest = NAN;

    for (int i = 0; i < 4; i++) {
        double value = measure(i);

        if (value == NAN) {
            printf("measurement %d is not usable\n", i);
        }
        if (value < highest) {
            highest = value;
        }
    }
    printf("highest: %.1f\n", highest);
    return 0;
}
