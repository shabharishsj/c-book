#include <stdbool.h>
#include <stdio.h>

/* 0.0 means "never measured". It is stored, and never calculated. */
static bool never_measured(double weight)
{
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wfloat-equal"
    return weight == 0.0;
#pragma GCC diagnostic pop
}

int main(void)
{
    const double weights[] = {71.5, 0.0, 70.9};

    for (int i = 0; i < 3; i++) {
        if (never_measured(weights[i])) {
            printf("day %d: no measurement\n", i + 1);
        } else {
            printf("day %d: %.1f kg\n", i + 1, weights[i]);
        }
    }
    return 0;
}
