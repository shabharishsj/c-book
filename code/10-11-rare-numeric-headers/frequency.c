#include <complex.h>
#include <math.h>
#include <stdio.h>

enum { SAMPLES = 32 };

static const double pi = 3.14159265358979323846;

/* How much of this rhythm is in the signal? turns: per SAMPLES values. */
static double strength(const double *signal, int turns)
{
    double complex sum = 0.0;

    for (int i = 0; i < SAMPLES; i++) {
        double angle = 2.0 * pi * turns * i / SAMPLES;

        sum += signal[i] * cexp(-angle * I);
    }
    return cabs(sum) * 2.0 / SAMPLES;
}

int main(void)
{
    double signal[SAMPLES] = {0.0};

    for (int i = 0; i < SAMPLES; i++) {     /* two notes at the same time */
        signal[i] = 3.0 * sin(2.0 * pi * 4 * i / SAMPLES)
                  + 1.5 * sin(2.0 * pi * 9 * i / SAMPLES);
    }
    for (int turns = 1; turns <= 10; turns++) {
        double s = strength(signal, turns);

        printf("%2d: %.2f ", turns, s);
        for (int k = 0; k < (int)lround(s * 10.0); k++) {
            printf("#");
        }
        printf("\n");
    }
    return 0;
}
