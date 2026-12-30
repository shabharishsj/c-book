#include <complex.h>
#include <stdio.h>

enum { ROWS = 21, COLUMNS = 61, MAX_STEPS = 50 };

/* After how many steps does z leave the circle? MAX_STEPS: not at all. */
static int steps_until_gone(double complex c)
{
    double complex z = 0.0;

    for (int steps = 1; steps <= MAX_STEPS; steps++) {
        z = z * z + c;
        if (cabs(z) > 2.0) {
            return steps;
        }
    }
    return MAX_STEPS;
}

static char shade(int steps)
{
    static const char shades[] = " .:-=+*";
    const int last = (int)sizeof shades - 2;    /* without the end mark */

    if (steps == MAX_STEPS) {
        return '#';
    }
    return shades[steps / 2 < last ? steps / 2 : last];
}

int main(void)
{
    for (int row = 0; row < ROWS; row++) {
        for (int col = 0; col < COLUMNS; col++) {
            double complex c = -2.1 + col * 0.05 + (1.0 - row * 0.1) * I;

            putchar(shade(steps_until_gone(c)));
        }
        putchar('\n');
    }
    return 0;
}
