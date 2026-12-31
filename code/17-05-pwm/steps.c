#include <math.h>
#include <stdio.h>

int main(void)
{
    const double clock = 25e6;
    const double frequencies[] = {50, 1000, 20000, 200000, 5000000};

    for (int i = 0; i < 5; i++) {
        double steps = clock / frequencies[i];

        printf("%8.0f Hz: %7.0f steps, %4.1f bits\n", frequencies[i], steps, log2(steps));
    }
    return 0;
}
